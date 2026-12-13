#pragma once
#include <windows.h>
#include <cstdint>
#include <string>
#include <stdexcept>
#include <vector>
#include <span>

namespace zoz::sdk {
// Optional managed-process/v1 extension. The host launches a hidden child,
// waits for Ready(), and signals stop before reclaiming its process job.
// Providers must clean up their own devices/helpers before returning.
class ManagedProcess {
public:
    ManagedProcess(int argc,wchar_t** argv) {
        try {
            for(int i=1;i<argc;) {
                const std::wstring key=argv[i];
                if(key==L"--port"||key==L"--stop-event"||key==L"--ready-event"||
                   key==L"--parent-pid"||key==L"--startup-handle") {
                    if(i+1>=argc)throw std::runtime_error("Missing managed argument.");
                    const std::wstring value=argv[i+1];
                    if(key==L"--port") {
                        std::size_t n{};
                        auto p=std::stoul(value,&n);
                        if(n!=value.size()||p>65535)throw std::runtime_error("Invalid port.");
                        port_=static_cast<std::uint16_t>(p);
                        has_port_=true;
                    }
                    else if(key==L"--stop-event")stop_=OpenEventW(SYNCHRONIZE,FALSE,value.c_str());
                    else if(key==L"--ready-event")ready_=OpenEventW(EVENT_MODIFY_STATE,FALSE,value.c_str());
                    else if(key==L"--parent-pid") {
                        std::size_t n{};
                        auto pid=std::stoul(value,&n);
                        if(n!=value.size()||!pid)throw std::runtime_error("Invalid parent.");
                        host_process_id_=pid;
                        parent_=OpenProcess(SYNCHRONIZE,FALSE,pid);
                        has_parent_pid_=true;
                    }
                    else if(key==L"--startup-handle") {
                        std::size_t n{};
                        auto handle=std::stoull(value,&n);
                        if(n!=value.size()||!handle)throw std::runtime_error("Invalid startup handle.");
                        startup_handle_=reinterpret_cast<HANDLE>(static_cast<std::uintptr_t>(handle));
                    }
                    i+=2;
                } else {
                    extra_args_.push_back(key);
                    ++i;
                }
            }
            // Note: Under Low-Integrity Restricted Token sandboxing against an elevated host,
            // OpenProcess(SYNCHRONIZE) may return nullptr by kernel MIC; `stop_` + JobObject
            // KILL_ON_JOB_CLOSE still guarantee immediate lifecycle reclamation.
            if(!has_port_||!stop_||!ready_||!has_parent_pid_)
                throw std::runtime_error("Managed provider must be enabled by the host.");
            if(startup_handle_) {
                std::uint32_t size{};
                if(!ReadExact(&size,sizeof(size))||size>4096)
                    throw std::runtime_error("Invalid private startup input.");
                startup_.resize(size);
                if(size&&!ReadExact(startup_.data(),size))
                    throw std::runtime_error("Truncated private startup input.");
            }
        }catch(...){Close();throw;}
    }
    ~ManagedProcess(){Close();}
    ManagedProcess(const ManagedProcess&)=delete;
    std::uint16_t Port()const{return port_;}
    const std::vector<std::wstring>& ExtraArgs()const noexcept{return extra_args_;}
    // Host identity only; this does not expose its process handle or secrets.
    std::uint32_t HostProcessId()const{return host_process_id_;}
    std::span<const std::uint8_t> StartupInput()const{return startup_;}
    void ClearStartupInput()noexcept{if(!startup_.empty())SecureZeroMemory(startup_.data(),startup_.size());startup_.clear();}
    bool TakeRuntimeInput(std::vector<std::uint8_t>& output) {
        if(!startup_handle_)return false;
        DWORD available{},peeked{};std::uint32_t size{};
        if(!PeekNamedPipe(startup_handle_,&size,sizeof(size),&peeked,&available,nullptr)) {
            const auto error=GetLastError();
            if(error==ERROR_BROKEN_PIPE||error==ERROR_PIPE_NOT_CONNECTED)return false;
            throw std::runtime_error("Cannot inspect private runtime input.");
        }
        if(peeked<sizeof(size))return false;
        if(!size||size>4096)throw std::runtime_error("Invalid private runtime input.");
        if(available<sizeof(size)+size)return false;
        if(!output.empty())SecureZeroMemory(output.data(),output.size());output.clear();
        if(!ReadExact(&size,sizeof(size)))throw std::runtime_error("Truncated private runtime input.");
        output.resize(size);
        if(!ReadExact(output.data(),size)) {
            SecureZeroMemory(output.data(),output.size());output.clear();
            throw std::runtime_error("Truncated private runtime input.");
        }
        return true;
    }
    void Ready(){if(!SetEvent(ready_))throw std::runtime_error("Cannot report readiness.");}
    bool Stopping(DWORD wait_ms=0)const {
        if(parent_) {
            HANDLE handles[]{stop_,parent_};
            return WaitForMultipleObjects(2,handles,FALSE,wait_ms)!=WAIT_TIMEOUT;
        }
        return WaitForSingleObject(stop_,wait_ms)!=WAIT_TIMEOUT;
    }
private:
    bool ReadExact(void* output,DWORD size) {
        auto* target=static_cast<std::uint8_t*>(output);
        while(size) {
            DWORD read{};
            if(!ReadFile(startup_handle_,target,size,&read,nullptr)||!read)return false;
            target+=read;size-=read;
        }
        return true;
    }
    void Close(){ClearStartupInput();for(auto h:{stop_,ready_,parent_,startup_handle_})if(h)CloseHandle(h);stop_=ready_=parent_=startup_handle_=nullptr;}
    HANDLE stop_{},ready_{},parent_{},startup_handle_{};
    std::vector<std::uint8_t> startup_;
    std::vector<std::wstring> extra_args_;
    std::uint16_t port_{};
    bool has_port_{};
    bool has_parent_pid_{};
    std::uint32_t host_process_id_{};
};
}
