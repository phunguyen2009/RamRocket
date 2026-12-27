// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#include "platform_tasks.hpp"

#include <windows.h>
#include <objbase.h>
#include <oleauto.h>
#include <taskschd.h>
#include <winhttp.h>

#include <algorithm>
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
    if (FAILED(hr) || !service) return false;

    VariantGuard empty;
    hr = service->Connect(empty.v, empty.v, empty.v, empty.v);
    if (FAILED(hr)) return false;

    BstrGuard rootPath(L"\\");
    hr = service->GetFolder(rootPath.value, rootFolder.Put());
    return SUCCEEDED(hr) && static_cast<bool>(rootFolder);
}

std::wstring ExtractDirectoryFromPath(const std::wstring& path) {
    const auto slash = path.find_last_of(L"\\/");
    if (slash == std::wstring::npos) return {};
    return path.substr(0, slash);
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
        return SUCCEEDED(hr) || hr == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    }

    const std::wstring cleanPath = FormatTaskActionPath(exePath);
    if (cleanPath.empty()) return false;

    ComPtr<ITaskDefinition> taskDef;
    if (FAILED(service->NewTask(0, taskDef.Put())) || !taskDef) return false;

    ComPtr<IRegistrationInfo> regInfo;
    if (SUCCEEDED(taskDef->get_RegistrationInfo(regInfo.Put())) && regInfo) {
        BstrGuard author(L"RamRocket");
        BstrGuard desc(L"Start RamRocket elevated on user logon without UAC prompt.");
        regInfo->put_Author(author.value);
        regInfo->put_Description(desc.value);
    }

    ComPtr<IPrincipal> principal;
    if (FAILED(taskDef->get_Principal(principal.Put())) || !principal) return false;
    principal->put_LogonType(TASK_LOGON_INTERACTIVE_TOKEN);
    principal->put_RunLevel(TASK_RUNLEVEL_HIGHEST);

    ComPtr<ITaskSettings> settings;
    if (FAILED(taskDef->get_Settings(settings.Put())) || !settings) return false;
    settings->put_Enabled(VARIANT_TRUE);
    settings->put_DisallowStartIfOnBatteries(VARIANT_FALSE);
    settings->put_StopIfGoingOnBatteries(VARIANT_FALSE);
    settings->put_MultipleInstances(TASK_INSTANCES_IGNORE_NEW);
    BstrGuard noLimit(L"PT0S");
    settings->put_ExecutionTimeLimit(noLimit.value);

    ComPtr<ITriggerCollection> triggers;
    if (FAILED(taskDef->get_Triggers(triggers.Put())) || !triggers) return false;

    ComPtr<ITrigger> trigger;
    if (FAILED(triggers->Create(TASK_TRIGGER_LOGON, trigger.Put())) || !trigger) return false;

    ComPtr<ILogonTrigger> logonTrigger;
    if (FAILED(trigger->QueryInterface(IID_ILogonTrigger, reinterpret_cast<void**>(logonTrigger.Put()))) || !logonTrigger) {
        return false;
    }
    BstrGuard trigId(L"RamRocketLogon");
    logonTrigger->put_Id(trigId.value);
    logonTrigger->put_Enabled(VARIANT_TRUE);

    ComPtr<IActionCollection> actions;
    if (FAILED(taskDef->get_Actions(actions.Put())) || !actions) return false;

    ComPtr<IAction> action;
    if (FAILED(actions->Create(TASK_ACTION_EXEC, action.Put())) || !action) return false;

    ComPtr<IExecAction> execAction;
    if (FAILED(action->QueryInterface(IID_IExecAction, reinterpret_cast<void**>(execAction.Put()))) || !execAction) {
        return false;
    }

    BstrGuard pathBstr(cleanPath);
    if (FAILED(execAction->put_Path(pathBstr.value))) return false;

    const std::wstring workDir = ExtractDirectoryFromPath(cleanPath);
    if (!workDir.empty()) {
        BstrGuard dirBstr(workDir);
        execAction->put_WorkingDirectory(dirBstr.value);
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
    return SUCCEEDED(hr);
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

bool ExtractJsonStringFieldAfter(const std::string& json, const char* fieldName,
                                 std::size_t& searchPos, std::string& outVal) {
    const std::string needle = std::string("\"") + fieldName + "\"";
    while (searchPos < json.size()) {
        const std::size_t kPos = json.find(needle, searchPos);
        if (kPos == std::string::npos) return false;
        std::size_t p = kPos + needle.size();
        while (p < json.size() && (json[p] == ' ' || json[p] == '\t' || json[p] == '\r' || json[p] == '\n')) ++p;
        if (p >= json.size() || json[p] != ':') {
            searchPos = kPos + needle.size();
            continue;
        }
        ++p;
        while (p < json.size() && (json[p] == ' ' || json[p] == '\t' || json[p] == '\r' || json[p] == '\n')) ++p;
        if (p >= json.size() || json[p] != '"') {
            searchPos = p;
            continue;
        }
        ++p;
        std::string val;
        bool closed = false;
        while (p < json.size()) {
            const char c = json[p++];
            if (c == '\\' && p < json.size()) {
                const char esc = json[p++];
                if (esc == '"' || esc == '\\' || esc == '/') val.push_back(esc);
                else if (esc == 'n') val.push_back('\n');
                else if (esc == 'r') val.push_back('\r');
                else if (esc == 't') val.push_back('\t');
            } else if (c == '"') {
                closed = true;
                break;
            } else {
                val.push_back(c);
            }
        }
        searchPos = p;
        if (closed) {
            outVal = std::move(val);
            return true;
        }
    }
    return false;
}

} // namespace

UpdateCheckResult ParseGitHubReleaseJson(const std::string& json, const Semver& currentVersion) {
    UpdateCheckResult res{};
    if (json.empty() || !currentVersion.valid) {
        res.error = "Invalid release response.";
        return res;
    }

    std::size_t tagPos = 0;
    std::string tag;
    if (!ExtractJsonStringFieldAfter(json, "tag_name", tagPos, tag)) {
        res.error = "Missing tag_name in GitHub response.";
        return res;
    }
    const Semver latest = ParseSemver(tag);
    if (!latest.valid) {
        res.error = "Unrecognized release version tag.";
        return res;
    }

    std::size_t urlPos = 0;
    std::string candidateUrl;
    std::string trustedUrl;
    while (ExtractJsonStringFieldAfter(json, "html_url", urlPos, candidateUrl)) {
        if (IsTrustedGitHubReleaseUrl(candidateUrl)) {
            trustedUrl = candidateUrl;
            break;
        }
    }
    if (trustedUrl.empty()) {
        res.error = "Untrusted or missing release URL.";
        return res;
    }

    res.ok = true;
    res.latestTag = tag;
    res.releaseUrl = trustedUrl;
    res.hasUpdate = (CompareSemver(latest, currentVersion) > 0);
    return res;
}

UpdateCheckResult CheckLatestGitHubRelease(const Semver& currentVersion) {
    UpdateCheckResult res{};
    WinHttpHandle session{WinHttpOpen(L"RamRocket-UpdateCheck",
                                      WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                      WINHTTP_NO_PROXY_NAME,
                                      WINHTTP_NO_PROXY_BYPASS, 0)};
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

    static constexpr wchar_t kHeaders[] = L"Accept: application/vnd.github+json\r\n";
    if (!WinHttpSendRequest(request.h, kHeaders, static_cast<DWORD>(-1),
                            WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(request.h, nullptr)) {
        res.error = "Could not reach GitHub Releases.";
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

    constexpr std::size_t kMaxBytes = 65536;
    std::string body;
    body.reserve(4096);
    for (;;) {
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(request.h, &avail) || avail == 0) break;
        const std::size_t toRead = (std::min)(static_cast<std::size_t>(avail), kMaxBytes - body.size());
        if (toRead == 0) break;
        std::vector<char> chunk(toRead);
        DWORD readBytes = 0;
        if (!WinHttpReadData(request.h, chunk.data(), static_cast<DWORD>(toRead), &readBytes) || readBytes == 0) {
            break;
        }
        body.append(chunk.data(), readBytes);
        if (body.size() >= kMaxBytes) break;
    }

    return ParseGitHubReleaseJson(body, currentVersion);
}

} // namespace ramrocket
