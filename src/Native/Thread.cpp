#include <assert.h>
#include <SDL3/SDL.h>

#include "Native/Thread.h"

static uint64_t gMainThreadId;

void ThreadSystem::Setup()
{
    gMainThreadId = (uint64_t)SDL_GetThreadID(nullptr);
}

void ThreadSystem::Shutdown()
{
    assert(gMainThreadId == SDL_GetThreadID(nullptr));

    gMainThreadId = 0;
}

bool ThreadSystem::IsMainThread()
{
    return gMainThreadId == (uint64_t)SDL_GetThreadID(nullptr);
}

uint32_t ThreadSystem::GetMainThreadId()
{
    return (uint32_t)gMainThreadId;
}

int32_t ThreadSystem::GetCpuCores()
{
    return SDL_GetNumLogicalCPUCores();
}

int64_t ThreadSystem::GetCpuTicks()
{
    return SDL_GetPerformanceCounter();
}

int64_t ThreadSystem::GetCpuFrequency()
{
    return SDL_GetPerformanceFrequency();
}

void ThreadSystem::Sleep(int64_t miliseconds)
{
    SDL_Delay(miliseconds);
}

void ThreadSystem::MicroSleep(int64_t microseconds)
{
    SDL_Delay(microseconds / 1000);

#if 0
    /* 'NTSTATUS NTAPI NtDelayExecution(BOOL Alerted, PLARGE_INTEGER time);' */
    /* 'typedef LONG NTSTATUS;' =)) */
    /* '#define NTAPI __stdcall' =)) */
    typedef LONG(__stdcall * NtDelayExecutionFN)(BOOL, PLARGE_INTEGER);
    
    static bool done_finding;
    static NtDelayExecutionFN NtDelayExecution;
    
    if (!NtDelayExecution && !done_finding)
    {
        done_finding = 1;
        HMODULE module = GetModuleHandleA("ntdll.dll");
        const char* func = "NtDelayExecution";
        NtDelayExecution = (NtDelayExecutionFN)GetProcAddress(module, func);
    }
    
    if (NtDelayExecution)
    {
        LARGE_INTEGER times;
        times.QuadPart = (LONGLONG)(-microseconds * 10); // Timer is precise as 100 nanoseconds
        NtDelayExecution(FALSE, &times);
    }
    else
    {
        Sleep((DWORD)(microseconds / (1000)));
    }
#endif
}

bool Thread::Start(ThreadFunc* func, void* data)
{
    SDL_Thread* handle = SDL_CreateThread(func, "", data);

    this->id        = (uint64_t)SDL_GetThreadID(handle);
    this->func      = func;
    this->data      = data;
    this->handle    = handle;

    return handle != NULL;
}

void Thread::Wait()
{
    int status;
    SDL_WaitThread((SDL_Thread*)handle, &status);
}

void ThreadMutex::Create()
{
    this->handle = SDL_CreateMutex();
}

void ThreadMutex::Destroy()
{
    SDL_DestroyMutex((SDL_Mutex*)this->handle);
    this->handle = nullptr;
}

void ThreadMutex::Lock()
{
    SDL_LockMutex((SDL_Mutex*)this->handle);
}

void ThreadMutex::Unlock()
{
    SDL_UnlockMutex((SDL_Mutex*)this->handle);
}

bool ThreadMutex::TryLock()
{
    return SDL_TryLockMutex((SDL_Mutex*)this->handle);
}

void ThreadSignal::Create()
{
    this->handle = SDL_CreateCondition();
}

void ThreadSignal::Destroy()
{
    SDL_DestroyCondition((SDL_Condition*)this->handle);
    this->handle = nullptr;
}

void ThreadSignal::Wait(const ThreadMutex* mutex)
{
    this->Wait(*mutex);
}

void ThreadSignal::Wait(const ThreadMutex& mutex)
{
    SDL_WaitCondition((SDL_Condition*)this->handle, (SDL_Mutex*)mutex.handle);
}

void ThreadSignal::Signal()
{
    SDL_SignalCondition((SDL_Condition*)this->handle);
}

void ThreadSignal::Broadcast()
{
    SDL_BroadcastCondition((SDL_Condition*)this->handle);
}

void ThreadSemaphore::Create(int32_t value)
{
    this->value = value;
    this->handle = SDL_CreateSemaphore(value);
}

void ThreadSemaphore::Destroy()
{
    SDL_DestroySemaphore((SDL_Semaphore*)this->handle);

    this->value = 0;
    this->handle = nullptr;
}

void ThreadSemaphore::Post()
{
    SDL_SignalSemaphore((SDL_Semaphore*)this->handle);
    this->value = SDL_GetSemaphoreValue((SDL_Semaphore*)this->handle);
}

void ThreadSemaphore::Wait()
{
    SDL_WaitSemaphore((SDL_Semaphore*)this->handle);
    this->value = SDL_GetSemaphoreValue((SDL_Semaphore*)this->handle);
}

bool ThreadSemaphore::TryWait()
{
    const bool result = SDL_TryWaitSemaphore((SDL_Semaphore*)this->handle);
    this->value = SDL_GetSemaphoreValue((SDL_Semaphore*)this->handle);
    return result;
}

void ThreadFiber::Create()
{
    //fiber->handle = (uintptr_t)CreateFiber(0, (LPFIBER_START_ROUTINE)fiber->func, fiber->data);
}

void ThreadFiber::Destroy()
{
    //DeleteFiber((void*)fiber->handle);
    //fiber->handle = 0;
}

void ThreadFiber::SwitchTo()
{
    //SwitchToFiber((void*)fiber->handle);
}
