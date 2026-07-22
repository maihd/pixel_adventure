#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "Memory.h"
#include "FileSystem.h"

#include <SDL3/SDL.h>

enum
{
    SEARCH_PATH_MAX_COUNT   = 16,
    SEARCH_PATH_MAX_LENGTH  = 1024,
};

static int32_t  gSearchPathCount;
static char     gSearchPaths[SEARCH_PATH_MAX_COUNT][SEARCH_PATH_MAX_LENGTH];


static int32_t IndexOfSearchPath(const char* path)
{
    for (int32_t i = 0; i < gSearchPathCount; i++)
    {
        if (strcmp(gSearchPaths[i], path) == 0)
        {
            return i;
        }
    }
    
    return -1;
}


bool FileSystem_AddSearchPath(const char* path)
{
    if (IndexOfSearchPath(path) == -1)
    {
        assert(gSearchPathCount < SEARCH_PATH_MAX_COUNT);

#if _WIN32
        strcpy(gSearchPaths[gSearchPathCount], path);
#else
        char* cwd = SDL_GetCurrentDirectory();
        strcpy(gSearchPaths[gSearchPathCount], cwd);
        strcpy(gSearchPaths[gSearchPathCount] + strlen(cwd), path);
        SDL_free(cwd);
#endif

        gSearchPathCount += 1;
        return true;
    }

    return false;
}


bool FileSystem_RemoveSearchPath(const char* path)
{
    int32_t index = IndexOfSearchPath(path);
    if (index > -1)
    {
        if (index < gSearchPathCount - 1)
        {
            memmove(&gSearchPaths[index], &gSearchPaths[index + 1], gSearchPathCount - index - 1);
        }

        gSearchPathCount--;
        return true;
    }

    return false;
}


bool FileSystem_GetExistsPath(char* buffer, int32_t length, const char* path)
{
    SDL_IOStream* file = SDL_IOFromFile(path, "r");
    if (file)
    {
        SDL_CloseIO(file);
        snprintf(buffer, length, "%s", path);
        return true;
    }

    char tempBuffer[SEARCH_PATH_MAX_LENGTH * 2];
    for (int32_t i = 0; i < gSearchPathCount; i++)
    {
        const char* searchPath = gSearchPaths[i];
        snprintf(tempBuffer, sizeof(tempBuffer), "%s/%s", searchPath, path);
        
        SDL_IOStream* file = SDL_IOFromFile(tempBuffer, "r");
        if (file)
        {
            SDL_CloseIO(file);
            snprintf(buffer, length, "%s", tempBuffer);
            return true;
        }
    }

    return false;
}


//bool FileSystem_GetAbsolutePath(char* buffer, int32_t length, const char* path);
//bool FileSystem_GetRelativePath(char* buffer, int32_t length, const char* path);

// -------------------------------------------------------------
// FileInterface functions prototype
// -------------------------------------------------------------

static bool     FileSystem_MemoryStream_Open(FileInterface* inteface, void* buffer, int32_t bufferSizeInBytes, FileStream* outStream);
static bool     FileSystem_MemoryStream_Close(FileStream* inteface);

static int32_t  FileSystem_MemoryStream_Read(FileStream* stream, void* outputBuffer, int32_t bufferSizeInBytes);
static int32_t  FileSystem_MemoryStream_Write(FileStream* stream, const void* inputBuffer, int32_t bufferSizeInBytes);

static bool     FileSystem_MemoryStream_Seek(FileStream* stream, SeekOffset offset, int32_t count);
static int32_t  FileSystem_MemoryStream_GetSize(const FileStream* stream);
static int32_t  FileSystem_MemoryStream_GetCursor(const FileStream* stream);

static bool     FileSystem_MemoryStream_Flush(FileStream* stream);
static bool     FileSystem_MemoryStream_IsAtEnd(const FileStream* stream);


static bool     FileSystem_StdIO_Open(FileInterface* system, const char* fileNamee, FileMode mode, FileStream* outStream);
static bool     FileSystem_StdIO_Close(FileStream* stream);

static int32_t  FileSystem_StdIO_Read(FileStream* stream, void* outputBuffer, int32_t bufferSizeInBytes);
static int32_t  FileSystem_StdIO_Write(FileStream* stream, const void* inputBuffer, int32_t bufferSizeInBytes);

static bool     FileSystem_StdIO_Seek(FileStream* stream, SeekOffset offset, int32_t count);
static int32_t  FileSystem_StdIO_GetSize(const FileStream* stream);
static int32_t  FileSystem_StdIO_GetCursor(const FileStream* stream);

static bool     FileSystem_StdIO_Flush(FileStream* stream);
static bool     FileSystem_StdIO_IsAtEnd(const FileStream* stream);

// -------------------------------------------------------------
// FileInterfaces
// -------------------------------------------------------------

static FileInterface gMemoryFileSystem = {
    (void*)FileSystem_MemoryStream_Open,
    FileSystem_MemoryStream_Close,

    FileSystem_MemoryStream_Read,
    FileSystem_MemoryStream_Write,

    FileSystem_MemoryStream_Seek,
    FileSystem_MemoryStream_GetSize,
    FileSystem_MemoryStream_GetCursor,

    FileSystem_MemoryStream_Flush,
    FileSystem_MemoryStream_IsAtEnd
};

static FileInterface gStdFileSystem = {
    (void*)FileSystem_StdIO_Open,
    FileSystem_StdIO_Close,

    FileSystem_StdIO_Read,
    FileSystem_StdIO_Write,

    FileSystem_StdIO_Seek,
    FileSystem_StdIO_GetSize,
    FileSystem_StdIO_GetCursor,

    FileSystem_StdIO_Flush,
    FileSystem_StdIO_IsAtEnd
};

// -------------------------------------------------------------
// FileStream functions
// -------------------------------------------------------------

bool FileStream_Open(FileStream* stream, const char* path, FileMode mode)
{
    return FileSystem_StdIO_Open(&gStdFileSystem, path, mode, stream);
}

bool FileStream_FromMemory(FileStream* stream, void* buffer, int32_t bufferSize)
{
    return FileSystem_MemoryStream_Open(&gMemoryFileSystem, buffer, bufferSize, stream);
}

// -------------------------------------------------------------
// FileInterface functions define
// -------------------------------------------------------------

bool FileSystem_MemoryStream_Open(FileInterface* inteface, void* inputBuffer, int32_t bufferSizeInBytes, FileStream* outStream)
{
    FileStream stream;
    stream.inteface      = inteface;
    stream.memory.buffer = inputBuffer;
    stream.memory.length = bufferSizeInBytes;
    stream.memory.cursor = 0;
    stream.memory.flags  = MemoryStreamFlags_None;

    *outStream = stream;
    return true;
}

bool FileSystem_MemoryStream_Close(FileStream* stream)
{
    if (stream && stream->inteface == &gMemoryFileSystem)
    {
        if (stream->memory.flags & MemoryStreamFlags_BufferOwner)
        {
            Memory_Free(stream->memory.buffer);
        }

        return true;
    }

    return false;
}

int32_t FileSystem_MemoryStream_Read(FileStream* stream, void* outputBuffer, int32_t bufferSizeInBytes)
{
    const int32_t readBytes = stream->memory.cursor + bufferSizeInBytes > stream->memory.length 
        ? stream->memory.length - stream->memory.cursor
        : bufferSizeInBytes;

    memcpy(outputBuffer, (uint8_t*)stream->memory.buffer + stream->memory.cursor, readBytes);
    stream->memory.cursor += readBytes;
    return readBytes;
}

int32_t FileSystem_MemoryStream_Write(FileStream* stream, const void* inputBuffer, int32_t bufferSizeInBytes)
{
    const int32_t writeBytes = stream->memory.cursor + bufferSizeInBytes > stream->memory.length
        ? stream->memory.length - stream->memory.cursor
        : bufferSizeInBytes;

    memcpy((uint8_t*)stream->memory.buffer + stream->memory.cursor, inputBuffer, writeBytes);
    stream->memory.cursor += writeBytes;
    return writeBytes;
}

bool FileSystem_MemoryStream_Seek(FileStream* stream, SeekOffset offset, int32_t count)
{
    int32_t cursor;
    switch (offset)
    {
    case SeekOffset_CurrentPosition:
        cursor = stream->memory.cursor + count;
        break;

    case SeekOffset_EndOfFile:
        cursor = stream->memory.length - count;
        break;

    case SeekOffset_StartOfFile:
        cursor = count;
        break;

    default:
        assert(false && "Invalid seek offset");
        cursor = -1;
        break;
    }

    if (cursor < 0 && cursor >= stream->memory.length)
    {
        return false;
    }

    stream->memory.cursor = cursor;
    return true;
}

int32_t FileSystem_MemoryStream_GetSize(const FileStream* stream)
{
    return stream->memory.length;
}

int32_t FileSystem_MemoryStream_GetCursor(const FileStream* stream)
{
    return stream->memory.cursor;
}

bool FileSystem_MemoryStream_Flush(FileStream* stream)
{
    return true;
}

bool FileSystem_MemoryStream_IsAtEnd(const FileStream* stream)
{
    return stream->memory.cursor == stream->memory.length;
}

bool FileSystem_StdIO_Open(FileInterface* system, const char* fileName, FileMode mode, FileStream* outStream)
{
    char stdMode[6];
    char* ptrMode = stdMode;

    if (mode & FileMode_Read)
    {
        *ptrMode++ = 'r';
    }

    if (mode & FileMode_Write)
    {
        *ptrMode++ = 'w';
    }

    if (mode & FileMode_Binary)
    {
        *ptrMode++ = 'b';
    }

    if (mode & FileMode_Append)
    {
        *ptrMode++ = '+';
    }

    *ptrMode++ = '\0';

    SDL_IOStream* handle = SDL_IOFromFile(fileName, stdMode);
    if (!handle)
    {
        return false;
    }

    FileStream stream;
    stream.inteface = system;
    stream.handle   = handle;

    *outStream = stream;
    return true;
}

bool FileSystem_StdIO_Close(FileStream* stream)
{
    if (stream && stream->inteface == &gStdFileSystem)
    {
        SDL_CloseIO((SDL_IOStream*)stream->handle);
        stream->handle = NULL;
        return true;
    }

    return false;
}

int32_t FileSystem_StdIO_Read(FileStream* stream, void* outputBuffer, int32_t bufferSizeInBytes)
{
    return (int32_t)SDL_ReadIO((SDL_IOStream*)stream->handle, outputBuffer, bufferSizeInBytes);
}

int32_t FileSystem_StdIO_Write(FileStream* stream, const void* inputBuffer, int32_t bufferSizeInBytes)
{
    return (int32_t)SDL_WriteIO((SDL_IOStream*)stream->handle, inputBuffer, bufferSizeInBytes);
}

bool FileSystem_StdIO_Seek(FileStream* stream, SeekOffset offset, int32_t count)
{
    SDL_IOWhence whence;
    switch (offset)
    {
    case SeekOffset_CurrentPosition:
        whence = SDL_IO_SEEK_CUR;
        break;

    case SeekOffset_EndOfFile:
        whence = SDL_IO_SEEK_END;
        break;

    case SeekOffset_StartOfFile:
        whence = SDL_IO_SEEK_SET;
        break;

    default:
        assert(false && "Invalid seek offset");
        // whence = SDL_IO_SEEK_NONE;
        break;
    }

    return SDL_SeekIO((SDL_IOStream*)stream->handle, count, whence) > 0;
}

int32_t FileSystem_StdIO_GetSize(const FileStream* stream)
{
    return (int32_t)SDL_GetIOSize((SDL_IOStream*)stream->handle);
}

int32_t FileSystem_StdIO_GetCursor(const FileStream* stream)
{
    return (int32_t)SDL_TellIO((SDL_IOStream*)stream->handle);
}

bool FileSystem_StdIO_Flush(FileStream* stream)
{
    return SDL_FlushIO((SDL_IOStream*)stream->handle);
}

bool FileSystem_StdIO_IsAtEnd(const FileStream* stream)
{
    return SDL_GetIOStatus((SDL_IOStream*)stream->handle) == SDL_IO_STATUS_EOF;
}

//! LEAVE AN EMPTY LINE HERE, REQUIRE BY GCC/G++
