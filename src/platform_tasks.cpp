// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#include "platform_tasks.hpp"

#include <windows.h>
#include <objbase.h>
#include <oleauto.h>
#include <taskschd.h>

#include <cwchar>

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

} // namespace ramrocket
