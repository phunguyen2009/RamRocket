// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#include "platform_tasks.hpp"
#include "config.hpp"

#include <windows.h>
#include <objbase.h>
#include <oleauto.h>
#include <sddl.h>
#include <taskschd.h>
#include <winhttp.h>

#include <algorithm>
#include <atomic>
#include <cwchar>
#include <vector>

namespace ramrocket {

namespace {

constexpr wchar_t kScheduledTaskName[] = L"RamRocket";

struct ComInitGuard {
    bool initialized = false;
    bool usable = false;

    ComInitGuard() {
        const HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        if (hr == S_OK || hr == S_FALSE) {
            initialized = true;
            usable = true;
        } else if (hr == RPC_E_CHANGED_MODE) {
            usable = true;
        }
    }

    ~ComInitGuard() {
        if (initialized) {
            CoUninitialize();
        }
    }

    ComInitGuard(const ComInitGuard&) = delete;
    ComInitGuard& operator=(const ComInitGuard&) = delete;
};

template <typename T>
struct ComPtr {
    T* ptr = nullptr;

    ~ComPtr() { Release(); }
    ComPtr() = default;
    ComPtr(const ComPtr&) = delete;
    ComPtr& operator=(const ComPtr&) = delete;

    void Release() {
        if (ptr) {
            ptr->Release();
            ptr = nullptr;
        }
    }

    T** Put() {
        Release();
        return &ptr;
    }

    T* operator->() const { return ptr; }
    explicit operator bool() const { return ptr != nullptr; }
};

struct BstrGuard {
    BSTR value = nullptr;

    explicit BstrGuard(const wchar_t* s) : value(s ? SysAllocString(s) : nullptr) {}
    explicit BstrGuard(const std::wstring& s)
        : value(!s.empty() ? SysAllocStringLen(s.data(), static_cast<UINT>(s.size())) : nullptr) {}
    BstrGuard() = default;

    ~BstrGuard() {
        if (value) SysFreeString(value);
    }

    BstrGuard(const BstrGuard&) = delete;
    BstrGuard& operator=(const BstrGuard&) = delete;
};

struct VariantGuard {
    VARIANT v{};

    VariantGuard() { VariantInit(&v); }
    ~VariantGuard() { VariantClear(&v); }

    VariantGuard(const VariantGuard&) = delete;
    VariantGuard& operator=(const VariantGuard&) = delete;
};

bool ConnectRootTaskFolder(ComPtr<ITaskService>& service, ComPtr<ITaskFolder>& rootFolder) {
    HRESULT hr = CoCreateInstance(
        CLSID_TaskScheduler, nullptr, CLSCTX_INPROC_SERVER,
        IID_ITaskService, reinterpret_cast<void**>(service.Put()));
    if (FAILED(hr) || !service) {
        DiagLogCode(L"TaskScheduler", L"CoCreateInstance failed", static_cast<long long>(hr));
        return false;
    }

    VariantGuard empty;
    hr = service->Connect(empty.v, empty.v, empty.v, empty.v);
    if (FAILED(hr)) {
        DiagLogCode(L"TaskScheduler", L"ITaskService::Connect failed", static_cast<long long>(hr));
        return false;
    }

    BstrGuard rootPath(L"\\");
    hr = service->GetFolder(rootPath.value, rootFolder.Put());
    if (FAILED(hr) || !rootFolder) {
        DiagLogCode(L"TaskScheduler", L"GetFolder failed", static_cast<long long>(hr));
        return false;
    }
    return true;
}

std::wstring ExtractDirectoryFromPath(const std::wstring& path) {
    const auto slash = path.find_last_of(L"\\/");
    if (slash == std::wstring::npos) return {};
    return path.substr(0, slash);
}

std::wstring GetCurrentUserSidString() {
    HANDLE rawToken = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &rawToken)) {
        return {};
    }
    ScopedHandle token{rawToken};

    DWORD needed = 0;
    GetTokenInformation(token.h, TokenUser, nullptr, 0, &needed);
    if (needed == 0) return {};

    std::vector<unsigned char> buf(needed);
    if (!GetTokenInformation(token.h, TokenUser, buf.data(), needed, &needed)) {
        return {};
    }
    const auto* tu = reinterpret_cast<const TOKEN_USER*>(buf.data());
    LPWSTR sidStr = nullptr;
    if (!ConvertSidToStringSidW(tu->User.Sid, &sidStr) || !sidStr) {
        return {};
    }
    std::wstring out(sidStr);
    LocalFree(sidStr);
    return out;
}

std::wstring GetEnvVarString(const wchar_t* name) {
    const DWORD needed = GetEnvironmentVariableW(name, nullptr, 0);
    if (needed <= 1) return {};
    std::wstring out(static_cast<std::size_t>(needed - 1), L'\0');
    const DWORD written = GetEnvironmentVariableW(name, out.data(), needed);
    if (written == 0 || written >= needed) return {};
    out.resize(written);
    return out;
}

bool HasDirectoryPrefix(const std::wstring& fullPath, const std::wstring& dirPrefix) {
    if (fullPath.empty() || dirPrefix.empty()) return false;
    std::wstring p = dirPrefix;
    while (!p.empty() && (p.back() == L'\\' || p.back() == L'/')) p.pop_back();
    if (p.empty() || fullPath.size() <= p.size()) return false;
    if (_wcsnicmp(fullPath.c_str(), p.c_str(), p.size()) != 0) return false;
    const wchar_t sep = fullPath[p.size()];
    return sep == L'\\' || sep == L'/';
}

} // namespace

std::wstring FormatTaskActionPath(const std::wstring& exePath) {
    if (exePath.empty()) return {};
    const auto start = exePath.find_first_not_of(L" \t\"");
    if (start == std::wstring::npos) return {};
    const auto end = exePath.find_last_not_of(L" \t\"");
    const std::wstring trimmed = exePath.substr(start, end - start + 1);
    if (trimmed.empty()) return {};
    for (wchar_t c : trimmed) {
        if (c < 0x20 || c == L'"') {
            return {};
        }
    }
    return trimmed;
}

bool IsPathInAdminProtectedDirectory(const std::wstring& exePath) {
    const std::wstring clean = FormatTaskActionPath(exePath);
    if (clean.empty()) return false;
    const std::wstring pf = GetEnvVarString(L"ProgramFiles");
    const std::wstring pf86 = GetEnvVarString(L"ProgramFiles(x86)");
    const std::wstring winDir = GetEnvVarString(L"SystemRoot");
    return HasDirectoryPrefix(clean, pf) ||
           HasDirectoryPrefix(clean, pf86) ||
           HasDirectoryPrefix(clean, winDir);
}

bool IsElevatedStartupTaskEnabled(const std::wstring& exePath) {
    const std::wstring expected = FormatTaskActionPath(exePath);
    if (expected.empty()) return false;

    ComInitGuard com;
    if (!com.usable) return false;

    ComPtr<ITaskService> service;
    ComPtr<ITaskFolder> rootFolder;
    if (!ConnectRootTaskFolder(service, rootFolder)) return false;

    ComPtr<IRegisteredTask> task;
    BstrGuard taskName(kScheduledTaskName);
    if (FAILED(rootFolder->GetTask(taskName.value, task.Put())) || !task) {
        return false;
    }

    VARIANT_BOOL enabled = VARIANT_FALSE;
    if (FAILED(task->get_Enabled(&enabled)) || enabled == VARIANT_FALSE) {
        return false;
    }

    ComPtr<ITaskDefinition> def;
    if (FAILED(task->get_Definition(def.Put())) || !def) return false;

    ComPtr<IPrincipal> principal;
    TASK_RUNLEVEL_TYPE runLevel = TASK_RUNLEVEL_LUA;
    if (FAILED(def->get_Principal(principal.Put())) || !principal ||
        FAILED(principal->get_RunLevel(&runLevel)) || runLevel != TASK_RUNLEVEL_HIGHEST) {
        return false;
    }

    ComPtr<IActionCollection> actions;
    if (FAILED(def->get_Actions(actions.Put())) || !actions) return false;

    ComPtr<IAction> action;
    if (FAILED(actions->get_Item(1, action.Put())) || !action) return false;

    ComPtr<IExecAction> execAction;
    if (FAILED(action->QueryInterface(IID_IExecAction, reinterpret_cast<void**>(execAction.Put()))) || !execAction) {
        return false;
    }

    BstrGuard storedPath;
    if (FAILED(execAction->get_Path(&storedPath.value)) || !storedPath.value) {
        return false;
    }

    const std::wstring actual = FormatTaskActionPath(storedPath.value);
    return !actual.empty() && (_wcsicmp(actual.c_str(), expected.c_str()) == 0);
}

bool SetElevatedStartupTaskEnabled(bool enable, const std::wstring& exePath) {
    ComInitGuard com;
    if (!com.usable) return false;

    ComPtr<ITaskService> service;
    ComPtr<ITaskFolder> rootFolder;
    if (!ConnectRootTaskFolder(service, rootFolder)) return false;

    BstrGuard taskName(kScheduledTaskName);
    if (!enable) {
        const HRESULT hr = rootFolder->DeleteTask(taskName.value, 0);
        if (FAILED(hr) && hr != HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND)) {
            DiagLogCode(L"TaskScheduler", L"DeleteTask failed", static_cast<long long>(hr));
            return false;
        }
        return true;
    }

    const std::wstring cleanPath = FormatTaskActionPath(exePath);
    if (cleanPath.empty()) return false;

    const std::wstring userSid = GetCurrentUserSidString();
    if (userSid.empty()) {
        DiagLog(L"TaskScheduler", L"Could not resolve current user SID");
        return false;
    }

    ComPtr<ITaskDefinition> taskDef;
    if (FAILED(service->NewTask(0, taskDef.Put())) || !taskDef) return false;

    ComPtr<IRegistrationInfo> regInfo;
    if (SUCCEEDED(taskDef->get_RegistrationInfo(regInfo.Put())) && regInfo) {
        BstrGuard author(L"RamRocket");
        BstrGuard desc(L"Start RamRocket elevated on current user logon without UAC prompt.");
        regInfo->put_Author(author.value);
        regInfo->put_Description(desc.value);
    }

    ComPtr<IPrincipal> principal;
    if (FAILED(taskDef->get_Principal(principal.Put())) || !principal) return false;
    BstrGuard sidBstr(userSid);
    if (!sidBstr.value || FAILED(principal->put_UserId(sidBstr.value))) return false;
    if (FAILED(principal->put_LogonType(TASK_LOGON_INTERACTIVE_TOKEN))) return false;
    if (FAILED(principal->put_RunLevel(TASK_RUNLEVEL_HIGHEST))) return false;

    ComPtr<ITaskSettings> settings;
    if (FAILED(taskDef->get_Settings(settings.Put())) || !settings) return false;
    if (FAILED(settings->put_Enabled(VARIANT_TRUE))) return false;
    if (FAILED(settings->put_DisallowStartIfOnBatteries(VARIANT_FALSE))) return false;
    if (FAILED(settings->put_StopIfGoingOnBatteries(VARIANT_FALSE))) return false;
    if (FAILED(settings->put_MultipleInstances(TASK_INSTANCES_IGNORE_NEW))) return false;
    BstrGuard noLimit(L"PT0S");
    if (!noLimit.value || FAILED(settings->put_ExecutionTimeLimit(noLimit.value))) return false;

    ComPtr<ITriggerCollection> triggers;
    if (FAILED(taskDef->get_Triggers(triggers.Put())) || !triggers) return false;

    ComPtr<ITrigger> trigger;
    if (FAILED(triggers->Create(TASK_TRIGGER_LOGON, trigger.Put())) || !trigger) return false;

    ComPtr<ILogonTrigger> logonTrigger;
    if (FAILED(trigger->QueryInterface(IID_ILogonTrigger, reinterpret_cast<void**>(logonTrigger.Put()))) || !logonTrigger) {
        return false;
    }
    BstrGuard trigId(L"RamRocketLogon");
    if (!trigId.value || FAILED(logonTrigger->put_Id(trigId.value))) return false;
    if (FAILED(logonTrigger->put_UserId(sidBstr.value))) return false;
    if (FAILED(logonTrigger->put_Enabled(VARIANT_TRUE))) return false;

    ComPtr<IActionCollection> actions;
    if (FAILED(taskDef->get_Actions(actions.Put())) || !actions) return false;

    ComPtr<IAction> action;
    if (FAILED(actions->Create(TASK_ACTION_EXEC, action.Put())) || !action) return false;

    ComPtr<IExecAction> execAction;
    if (FAILED(action->QueryInterface(IID_IExecAction, reinterpret_cast<void**>(execAction.Put()))) || !execAction) {
        return false;
    }

    BstrGuard pathBstr(cleanPath);
    if (!pathBstr.value || FAILED(execAction->put_Path(pathBstr.value))) return false;

    const std::wstring workDir = ExtractDirectoryFromPath(cleanPath);
    if (!workDir.empty()) {
        BstrGuard dirBstr(workDir);
        if (!dirBstr.value || FAILED(execAction->put_WorkingDirectory(dirBstr.value))) return false;
    }

    VariantGuard empty;
    ComPtr<IRegisteredTask> registered;
    const HRESULT hr = rootFolder->RegisterTaskDefinition(
        taskName.value,
        taskDef.ptr,
        TASK_CREATE_OR_UPDATE,
        empty.v,
        empty.v,
        TASK_LOGON_INTERACTIVE_TOKEN,
        empty.v,
        registered.Put());
    if (FAILED(hr)) {
        DiagLogCode(L"TaskScheduler", L"RegisterTaskDefinition failed", static_cast<long long>(hr));
        return false;
    }
    return true;
}

namespace {

struct WinHttpHandle {
    HINTERNET h = nullptr;
    explicit WinHttpHandle(HINTERNET handle = nullptr) : h(handle) {}
    ~WinHttpHandle() {
        if (h) WinHttpCloseHandle(h);
    }
    WinHttpHandle(const WinHttpHandle&) = delete;
    WinHttpHandle& operator=(const WinHttpHandle&) = delete;
};

int ParseHex4(const std::string& s, std::size_t pos) {
    if (pos + 4 > s.size()) return -1;
    int v = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        const char c = s[pos + i];
        int nib = -1;
        if (c >= '0' && c <= '9') nib = c - '0';
        else if (c >= 'a' && c <= 'f') nib = 10 + (c - 'a');
        else if (c >= 'A' && c <= 'F') nib = 10 + (c - 'A');
        else return -1;
        v = (v << 4) | nib;
    }
    return v;
}

void AppendUtf8Codepoint(std::string& out, unsigned int cp) {
    if (cp <= 0x7Fu) {
        out.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FFu) {
        out.push_back(static_cast<char>(0xC0u | ((cp >> 6) & 0x1Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    } else if (cp <= 0xFFFFu) {
        out.push_back(static_cast<char>(0xE0u | ((cp >> 12) & 0x0Fu)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    }
}

bool ReadJsonStringLiteral(const std::string& json, std::size_t& pos, std::string& out) {
    if (pos >= json.size() || json[pos] != '"') return false;
    ++pos;
    out.clear();
    while (pos < json.size()) {
        const char c = json[pos++];
        if (c == '"') {
            return true;
        }
        if (c == '\\') {
            if (pos >= json.size()) return false;
            const char esc = json[pos++];
            switch (esc) {
                case '"': case '\\': case '/': out.push_back(esc); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                case 'u': {
                    const int cp = ParseHex4(json, pos);
                    if (cp < 0) return false;
                    pos += 4;
                    AppendUtf8Codepoint(out, static_cast<unsigned int>(cp));
                    break;
                }
                default:
                    out.push_back(esc);
                    break;
            }
        } else {
            out.push_back(c);
        }
    }
    return false;
}

void SkipJsonWhitespace(const std::string& json, std::size_t& pos) {
    while (pos < json.size() &&
           (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n')) {
        ++pos;
    }
}

bool SkipJsonValue(const std::string& json, std::size_t& pos) {
    SkipJsonWhitespace(json, pos);
    if (pos >= json.size()) return false;
    const char c = json[pos];
    if (c == '"') {
        std::string ignored;
        return ReadJsonStringLiteral(json, pos, ignored);
    }
    if (c == '{' || c == '[') {
        const char openCh = c;
        const char closeCh = (c == '{') ? '}' : ']';
        int depth = 0;
        while (pos < json.size()) {
            const char cur = json[pos];
            if (cur == '"') {
                std::string ignored;
                if (!ReadJsonStringLiteral(json, pos, ignored)) return false;
                continue;
            }
            if (cur == openCh) ++depth;
            else if (cur == closeCh) {
                --depth;
                ++pos;
                if (depth == 0) return true;
                continue;
            }
            ++pos;
        }
        return false;
    }
    while (pos < json.size() && json[pos] != ',' && json[pos] != '}' && json[pos] != ']' &&
           json[pos] != ' ' && json[pos] != '\t' && json[pos] != '\r' && json[pos] != '\n') {
        ++pos;
    }
    return true;
}

// Extracts only depth-1 string fields of the root JSON object so nested objects
// (e.g. author.html_url) or release notes markdown cannot spoof tag_name / html_url.
void ExtractTopLevelReleaseFields(const std::string& json, std::string& outTag, std::string& outHtmlUrl) {
    std::size_t pos = 0;
    SkipJsonWhitespace(json, pos);
    if (pos >= json.size() || json[pos] != '{') return;
    ++pos;

    while (pos < json.size()) {
        SkipJsonWhitespace(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        if (json[pos] == ',') { ++pos; continue; }

        std::string key;
        if (!ReadJsonStringLiteral(json, pos, key)) break;
        SkipJsonWhitespace(json, pos);
        if (pos >= json.size() || json[pos] != ':') break;
        ++pos;
        SkipJsonWhitespace(json, pos);
        if (pos >= json.size()) break;

        if ((key == "tag_name" || key == "html_url") && json[pos] == '"') {
            std::string val;
            if (!ReadJsonStringLiteral(json, pos, val)) break;
            if (key == "tag_name" && outTag.empty()) outTag = std::move(val);
            else if (key == "html_url" && outHtmlUrl.empty()) outHtmlUrl = std::move(val);
            if (!outTag.empty() && !outHtmlUrl.empty()) break;
        } else {
            if (!SkipJsonValue(json, pos)) break;
        }
    }
}

// Self-refcounted async context shared between CheckLatestGitHubRelease and WinHTTP callback.
// Eliminates cross-thread WinHttpCloseHandle races and use-after-free on cancellation.
struct WinHttpAsyncCtx {
    std::atomic<int> refs{1};
    HANDLE ioEvent = nullptr;
    std::atomic<DWORD> lastStatus{0};
    std::atomic<DWORD> lastError{0};
    std::atomic<DWORD> bytesResult{0};
    std::vector<char> readBuf;

    WinHttpAsyncCtx() : ioEvent(CreateEventW(nullptr, FALSE, FALSE, nullptr)) {}
    ~WinHttpAsyncCtx() {
        if (ioEvent) CloseHandle(ioEvent);
    }

    void AddRef() { refs.fetch_add(1, std::memory_order_relaxed); }
    void Release() {
        if (refs.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            delete this;
        }
    }
};

void CALLBACK WinHttpAsyncCallback(
    HINTERNET /*hInternet*/,
    DWORD_PTR dwContext,
    DWORD dwInternetStatus,
    LPVOID lpvStatusInformation,
    DWORD dwStatusInformationLength) {
    auto* ctx = reinterpret_cast<WinHttpAsyncCtx*>(dwContext);
    if (!ctx) return;

    switch (dwInternetStatus) {
        case WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE:
        case WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE:
            ctx->lastStatus.store(dwInternetStatus, std::memory_order_release);
            SetEvent(ctx->ioEvent);
            break;

        case WINHTTP_CALLBACK_STATUS_DATA_AVAILABLE:
            if (lpvStatusInformation && dwStatusInformationLength >= sizeof(DWORD)) {
                ctx->bytesResult.store(*reinterpret_cast<const DWORD*>(lpvStatusInformation),
                                       std::memory_order_release);
            } else {
                ctx->bytesResult.store(0, std::memory_order_release);
            }
            ctx->lastStatus.store(dwInternetStatus, std::memory_order_release);
            SetEvent(ctx->ioEvent);
            break;

        case WINHTTP_CALLBACK_STATUS_READ_COMPLETE:
            ctx->bytesResult.store(dwStatusInformationLength, std::memory_order_release);
            ctx->lastStatus.store(dwInternetStatus, std::memory_order_release);
            SetEvent(ctx->ioEvent);
            break;

        case WINHTTP_CALLBACK_STATUS_REQUEST_ERROR:
            if (lpvStatusInformation && dwStatusInformationLength >= sizeof(WINHTTP_ASYNC_RESULT)) {
                const auto* ar = reinterpret_cast<const WINHTTP_ASYNC_RESULT*>(lpvStatusInformation);
                ctx->lastError.store(ar->dwError, std::memory_order_release);
            }
            ctx->lastStatus.store(dwInternetStatus, std::memory_order_release);
            SetEvent(ctx->ioEvent);
            break;

        case WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING:
            ctx->Release();
            break;

        default:
            break;
    }
}

} // namespace

UpdateCheckResult ParseGitHubReleaseJson(const std::string& json, const Semver& currentVersion) {
    UpdateCheckResult res{};
    if (json.empty() || !currentVersion.valid) {
        res.error = "Invalid release response.";
        return res;
    }

    std::string tag;
    std::string htmlUrl;
    ExtractTopLevelReleaseFields(json, tag, htmlUrl);
    if (tag.empty()) {
        res.error = "Missing tag_name in GitHub response.";
        return res;
    }
    const Semver latest = ParseSemver(tag);
    if (!latest.valid) {
        res.error = "Unrecognized release version tag.";
        return res;
    }
    if (!IsTrustedGitHubReleaseUrl(htmlUrl)) {
        res.error = "Untrusted or missing release URL.";
        return res;
    }

    res.ok = true;
    res.latestTag = tag;
    res.releaseUrl = htmlUrl;
    res.hasUpdate = (CompareSemver(latest, currentVersion) > 0);
    return res;
}

UpdateCancelState::UpdateCancelState()
    : cancelEvent_(CreateEventW(nullptr, TRUE, FALSE, nullptr)) {}

UpdateCancelState::~UpdateCancelState() {
    if (cancelEvent_) {
        CloseHandle(static_cast<HANDLE>(cancelEvent_));
        cancelEvent_ = nullptr;
    }
}

bool UpdateCancelState::IsCancelled() const {
    return cancelled_.load(std::memory_order_acquire);
}

void UpdateCancelState::Cancel() {
    cancelled_.store(true, std::memory_order_release);
    if (cancelEvent_) {
        SetEvent(static_cast<HANDLE>(cancelEvent_));
    }
}

UpdateCheckResult CheckLatestGitHubRelease(const Semver& currentVersion, UpdateCancelState* cancel) {
    UpdateCheckResult res{};
    if (cancel && cancel->IsCancelled()) {
        res.error = "Update check cancelled.";
        return res;
    }

    WinHttpHandle session{WinHttpOpen(L"RamRocket-UpdateCheck",
                                      WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                      WINHTTP_NO_PROXY_NAME,
                                      WINHTTP_NO_PROXY_BYPASS,
                                      WINHTTP_FLAG_ASYNC)};
    if (!session.h) {
        res.error = "WinHTTP initialization failed.";
        return res;
    }
    WinHttpSetTimeouts(session.h, 5000, 5000, 5000, 5000);

    WinHttpHandle connect{WinHttpConnect(session.h, L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0)};
    if (!connect.h) {
        res.error = "Could not connect to api.github.com.";
        return res;
    }

    WinHttpHandle request{WinHttpOpenRequest(
        connect.h, L"GET", L"/repos/phunguyen2009/RamRocket/releases/latest",
        nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE)};
    if (!request.h) {
        res.error = "Could not create HTTPS request.";
        return res;
    }

    struct CtxReleaser {
        WinHttpAsyncCtx* p = nullptr;
        ~CtxReleaser() { if (p) p->Release(); }
    };
    CtxReleaser ctxHolder{new WinHttpAsyncCtx()};
    WinHttpAsyncCtx* ctx = ctxHolder.p;
    if (!ctx->ioEvent) {
        res.error = "WinHTTP event initialization failed.";
        return res;
    }

    DWORD_PTR ctxVal = reinterpret_cast<DWORD_PTR>(ctx);
    if (!WinHttpSetOption(request.h, WINHTTP_OPTION_CONTEXT_VALUE, &ctxVal, sizeof(ctxVal))) {
        res.error = "WinHTTP context setup failed.";
        return res;
    }

    // Add callback's reference right before registering HANDLE_CLOSING callback.
    ctx->AddRef();
    const WINHTTP_STATUS_CALLBACK prevCb = WinHttpSetStatusCallback(
        request.h,
        &WinHttpAsyncCallback,
        WINHTTP_CALLBACK_FLAG_ALL_COMPLETIONS | WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING,
        0);
    if (prevCb == WINHTTP_INVALID_STATUS_CALLBACK) {
        ctx->Release();
        res.error = "WinHTTP callback registration failed.";
        return res;
    }

    auto waitForStatus = [&](DWORD expectedStatus) -> bool {
        HANDLE handles[2]{};
        DWORD count = 0;
        const bool hasCancel = (cancel && cancel->NativeEventHandle() != nullptr);
        if (hasCancel) {
            handles[count++] = static_cast<HANDLE>(cancel->NativeEventHandle());
        }
        handles[count++] = ctx->ioEvent;

        const DWORD waited = WaitForMultipleObjects(count, handles, FALSE, 8000);
        if (hasCancel && waited == WAIT_OBJECT_0) {
            res.error = "Update check cancelled.";
            return false;
        }
        const DWORD ioIndex = hasCancel ? (WAIT_OBJECT_0 + 1) : WAIT_OBJECT_0;
        if (waited != ioIndex) {
            res.error = "Timed out waiting for GitHub Releases.";
            return false;
        }
        const DWORD got = ctx->lastStatus.load(std::memory_order_acquire);
        if (got != expectedStatus) {
            res.error = "Could not reach GitHub Releases.";
            return false;
        }
        return true;
    };

    static constexpr wchar_t kHeaders[] = L"Accept: application/vnd.github+json\r\n";
    if (!WinHttpSendRequest(request.h, kHeaders, static_cast<DWORD>(-1),
                            WINHTTP_NO_REQUEST_DATA, 0, 0, ctxVal) ||
        !waitForStatus(WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE)) {
        if (res.error.empty()) res.error = "Could not reach GitHub Releases.";
        return res;
    }

    if (!WinHttpReceiveResponse(request.h, nullptr) ||
        !waitForStatus(WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE)) {
        if (res.error.empty()) res.error = "Could not reach GitHub Releases.";
        return res;
    }

    DWORD statusCode = 0;
    DWORD statusSize = sizeof(statusCode);
    if (!WinHttpQueryHeaders(request.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &statusCode, &statusSize,
                             WINHTTP_NO_HEADER_INDEX) ||
        statusCode != 200) {
        res.error = "GitHub Releases returned HTTP " + std::to_string(statusCode) + ".";
        return res;
    }

    constexpr std::size_t kMaxBytes = 262144;
    std::string body;
    body.reserve(8192);
    for (;;) {
        if (cancel && cancel->IsCancelled()) {
            res.error = "Update check cancelled.";
            return res;
        }
        if (!WinHttpQueryDataAvailable(request.h, nullptr) ||
            !waitForStatus(WINHTTP_CALLBACK_STATUS_DATA_AVAILABLE)) {
            if (cancel && cancel->IsCancelled()) {
                res.error = "Update check cancelled.";
                return res;
            }
            break;
        }
        const DWORD avail = ctx->bytesResult.load(std::memory_order_acquire);
        if (avail == 0) break;
        const std::size_t toRead = (std::min)(static_cast<std::size_t>(avail), kMaxBytes - body.size());
        if (toRead == 0) break;
        ctx->readBuf.resize(toRead);
        if (!WinHttpReadData(request.h, ctx->readBuf.data(), static_cast<DWORD>(toRead), nullptr) ||
            !waitForStatus(WINHTTP_CALLBACK_STATUS_READ_COMPLETE)) {
            if (cancel && cancel->IsCancelled()) {
                res.error = "Update check cancelled.";
                return res;
            }
            break;
        }
        const DWORD readBytes = ctx->bytesResult.load(std::memory_order_acquire);
        if (readBytes == 0) break;
        body.append(ctx->readBuf.data(), (std::min)(static_cast<std::size_t>(readBytes), ctx->readBuf.size()));
        if (body.size() >= kMaxBytes) break;
    }

    if (cancel && cancel->IsCancelled()) {
        res.error = "Update check cancelled.";
        return res;
    }
    return ParseGitHubReleaseJson(body, currentVersion);
}

} // namespace ramrocket
