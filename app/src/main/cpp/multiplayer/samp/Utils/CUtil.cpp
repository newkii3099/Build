//
// Created by roman on 11/19/2024.
//

#include <dlfcn.h>
#include <dirent.h>
#include <unistd.h>
#include <strings.h>
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "CUtil.h"
#include "gta-reversed/game_sa/Textures/TextureDatabaseRuntime.h"


uintptr_t CUtil::FindLib(const char* libname)
{
    void* handle = dlopen(libname, RTLD_LAZY);
    if (handle) {
        void* symbol = dlsym(handle, "JNI_OnLoad");
        if (symbol) {
            Dl_info info;
            if (dladdr(symbol, &info) != 0) {
                return reinterpret_cast<uintptr_t>(info.dli_fbase);
            }
        }
        dlclose(handle);
    }

    return 0;
}

static std::string NormalizeSlashes(const char* path)
{
    std::string out;
    if (!path) return out;
    out.reserve(strlen(path));
    bool prevSlash = false;
    for (const char* p = path; *p; ++p) {
        char ch = (*p == '\\') ? '/' : *p;
        if (ch == '/') {
            if (prevSlash) continue;
            prevSlash = true;
        } else {
            prevSlash = false;
        }
        out.push_back(ch);
    }
    while (out.size() > 1 && out.back() == '/') {
        out.pop_back();
    }
    return out;
}

static bool CopyResolved(const std::string& src, char* outPath, size_t outSize)
{
    if (!outPath || outSize == 0 || src.size() >= outSize) {
        return false;
    }
    memcpy(outPath, src.c_str(), src.size() + 1);
    return true;
}

bool CUtil::ResolveCaseInsensitivePath(const char* path, char* outPath, size_t outSize, bool resolveMissingLeafParent)
{
    if (!path || !path[0] || !outPath || outSize == 0) {
        return false;
    }

    std::string norm = NormalizeSlashes(path);
    if (norm.empty()) {
        return false;
    }

    if (access(norm.c_str(), F_OK) == 0) {
        return CopyResolved(norm, outPath, outSize);
    }

    static std::mutex s_cacheMutex;
    static std::unordered_map<std::string, std::string> s_pathCache;

    {
        std::lock_guard<std::mutex> lock(s_cacheMutex);
        auto it = s_pathCache.find(norm);
        if (it != s_pathCache.end() && access(it->second.c_str(), F_OK) == 0) {
            return CopyResolved(it->second, outPath, outSize);
        }
    }

    // Find the longest existing directory prefix to avoid walking from '/' on every lookup.
    std::string current;
    size_t tailStart = 0;
    size_t searchPos = norm.size();
    while (searchPos > 0) {
        size_t slash = norm.rfind('/', searchPos - 1);
        if (slash == std::string::npos) {
            break;
        }
        if (slash == 0) {
            current = "/";
            tailStart = 1;
            break;
        }
        std::string prefix = norm.substr(0, slash);
        if (access(prefix.c_str(), F_OK) == 0) {
            current = prefix;
            tailStart = slash + 1;
            break;
        }
        searchPos = slash;
    }

    if (current.empty()) {
        if (norm[0] == '/') {
            current = "/";
            tailStart = 1;
        } else {
            current = ".";
            tailStart = 0;
        }
    }

    std::vector<std::string> segments;
    size_t pos = tailStart;
    while (pos < norm.size()) {
        size_t next = norm.find('/', pos);
        if (next == std::string::npos) {
            segments.emplace_back(norm.substr(pos));
            break;
        }
        if (next > pos) {
            segments.emplace_back(norm.substr(pos, next - pos));
        }
        pos = next + 1;
    }

    if (segments.empty()) {
        return false;
    }

    for (size_t i = 0; i < segments.size(); ++i) {
        const std::string& seg = segments[i];
        std::string candidate = (current == "/") ? ("/" + seg) : (current + "/" + seg);
        if (access(candidate.c_str(), F_OK) == 0) {
            current = std::move(candidate);
            continue;
        }

        DIR* dir = opendir(current.c_str());
        if (!dir) {
            return false;
        }

        std::string matched;
        const bool needDir = (i + 1 < segments.size());
        struct dirent* entry = nullptr;
        while ((entry = readdir(dir)) != nullptr) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
                continue;
            }
            if (strcasecmp(entry->d_name, seg.c_str()) == 0) {
                if (needDir && entry->d_type != DT_DIR && entry->d_type != DT_LNK && entry->d_type != DT_UNKNOWN) {
                    continue;
                }
                matched = entry->d_name;
                break;
            }
        }
        closedir(dir);

        if (matched.empty()) {
            if (resolveMissingLeafParent && i + 1 == segments.size()) {
                current = (current == "/") ? ("/" + seg) : (current + "/" + seg);
                return CopyResolved(current, outPath, outSize);
            }
            return false;
        }

        current = (current == "/") ? ("/" + matched) : (current + "/" + matched);
    }

    {
        std::lock_guard<std::mutex> lock(s_cacheMutex);
        if (s_pathCache.size() >= 4096) {
            s_pathCache.clear();
        }
        s_pathCache[norm] = current;
    }

    return CopyResolved(current, outPath, outSize);
}

FILE* CUtil::OpenFileCaseInsensitive(const char* path, const char* mode, FILE* (*fopenFn)(const char*, const char*))
{
    FILE* (*fn)(const char*, const char*) = fopenFn ? fopenFn : ::fopen;
    if (!path || !path[0] || !mode) {
        return nullptr;
    }

    FILE* f = fn(path, mode);
    if (f != nullptr || errno != ENOENT) {
        return f;
    }

    const bool isWriteOrAppend = (strchr(mode, 'w') != nullptr || strchr(mode, 'a') != nullptr);
    char resolved[1024];
    if (ResolveCaseInsensitivePath(path, resolved, sizeof(resolved), isWriteOrAppend)) {
        if (strcmp(resolved, path) != 0) {
            return fn(resolved, mode);
        }
    }

    return nullptr;
}

static bool FileExistsReadable(const std::string& fullPath)
{
    FILE* f = CUtil::OpenFileCaseInsensitive(fullPath.c_str(), "rb");
    if (f) {
        fclose(f);
        return true;
    }
    return false;
}

static std::string ToLowerAscii(const char* s)
{
    std::string out = s ? s : "";
    std::transform(out.begin(), out.end(), out.begin(),
                   [](unsigned char c) { return (char)std::tolower(c); });
    return out;
}

RwTexture* CUtil::LoadTextureFromDB(const char* dbname, const char* texture)
{
    if (!dbname || !dbname[0] || !texture || !texture[0]) {
        return nullptr;
    }

    static std::unordered_set<std::string> s_attemptedDbs;
    std::string lowerDb = ToLowerAscii(dbname);

    TextureDatabaseRuntime* db_handle = TextureDatabaseRuntime::GetDatabase(dbname);
    if (!db_handle && lowerDb != dbname) {
        db_handle = TextureDatabaseRuntime::GetDatabase(lowerDb.c_str());
    }

    if (!db_handle && s_attemptedDbs.find(lowerDb) == s_attemptedDbs.end()) {
        s_attemptedDbs.insert(lowerDb);
        const char* candidates[2] = { dbname, lowerDb.c_str() };
        for (int i = 0; i < 2; i++) {
            if (i == 1 && lowerDb == dbname) continue;
            std::string relTxt = std::string("texdb/") + candidates[i] + "/" + candidates[i] + ".txt";
            std::string relTxtDirect = std::string("texdb/") + candidates[i] + ".txt";
            if (FileExistsReadable(BuildStoragePath(relTxt.c_str())) || FileExistsReadable(BuildStoragePath(relTxtDirect.c_str()))) {
                FLog("[TXD] Loading custom TextureDatabase: %s", candidates[i]);
                db_handle = TextureDatabaseRuntime::Load(candidates[i], false, TextureDatabaseFormat::DF_Default);
                if (db_handle) break;
            }
        }
    }

    if (!db_handle) {
        return nullptr;
    }

    TextureDatabaseRuntime::Register(db_handle);
    auto tex = CUtil::GetTexture(texture);
    TextureDatabaseRuntime::Unregister(db_handle);

    return tex;
}

RwTexture* CUtil::LoadTextureFromTxdFile(const char* txdName, const char* texture)
{
    if (!txdName || !txdName[0] || !texture || !texture[0]) {
        return nullptr;
    }

    static std::unordered_map<std::string, uintptr_t> s_txdCache;
    std::string lowerTxd = ToLowerAscii(txdName);

    auto it = s_txdCache.find(lowerTxd);
    if (it == s_txdCache.end()) {
        uintptr_t dict = 0;
        const char* names[2] = { txdName, lowerTxd.c_str() };
        const char* dirs[] = { "models/txd/", "txd/", "texdb/", "SAMP/txd/", "SAMP/", "models/", "" };

        for (int n = 0; n < 2 && !dict; n++) {
            if (n == 1 && lowerTxd == txdName) continue;
            for (const char* dir : dirs) {
                std::string fullPath = BuildStoragePath((std::string(dir) + names[n] + ".txd").c_str());
                if (FileExistsReadable(fullPath)) {
                    dict = ((uintptr_t(*)(const char*))(g_libGTASA + 0x5500A4))(fullPath.c_str()); // CFileLoader::LoadTexDictionary
                    FLog("[TXD] Loaded custom .txd file '%s' -> 0x%lx", fullPath.c_str(), (unsigned long)dict);
                    break;
                }
            }
            if (!dict) {
                std::string dlPath = std::string("/storage/emulated/0/Download/") + names[n] + ".txd";
                if (FileExistsReadable(dlPath)) {
                    dict = ((uintptr_t(*)(const char*))(g_libGTASA + 0x5500A4))(dlPath.c_str());
                    FLog("[TXD] Loaded custom .txd file '%s' -> 0x%lx", dlPath.c_str(), (unsigned long)dict);
                }
            }
        }
        s_txdCache[lowerTxd] = dict;
        it = s_txdCache.find(lowerTxd);
    }

    uintptr_t dict = it->second;
    if (!dict) {
        return nullptr;
    }

    RwTexture* tex = ((RwTexture*(*)(uintptr_t, const char*))(g_libGTASA + 0x76CD30))(dict, texture); // RwTexDictionaryFindNamedTexture
    if (tex) {
        ++tex->refCount;
    }
    return tex;
}

RwTexture* CUtil::GetTexture(const char* name)
{
    auto tex = TextureDatabaseRuntime::GetTexture(name);
    if (!tex)
    {
        if (name && name[0]) {
            static std::mutex s_missingTexMutex;
            static std::unordered_set<std::string> s_warnedMissingTex;
            bool shouldLog = false;
            {
                std::lock_guard<std::mutex> lock(s_missingTexMutex);
                if (s_warnedMissingTex.size() >= 2048) {
                    s_warnedMissingTex.clear();
                }
                shouldLog = s_warnedMissingTex.emplace(name).second;
            }
            if (shouldLog) {
                FLog("WARNING! No tex = %s", name);
            }
        }
        return nullptr;
    }
    ++tex->refCount;

    return tex;
}

void __fastcall CUtil::TransformPoint(RwV3d &result, const CSimpleTransform &t, const RwV3d &v)
{
    float cos_heading = cosf(t.m_fHeading);
    float sin_heading = sinf(t.m_fHeading);

    result = {
            t.m_vPosn.x + cos_heading * v.x - sin_heading * v.y,
            t.m_vPosn.y + sin_heading * v.x + cos_heading * v.y,
            v.z + t.m_vPosn.z
    };
}

float CUtil::GetDistanceBetween3DPoints(const RwV3d f, const RwV3d s)
{
    return sqrt(pow(s.x - f.x, 2) + pow(s.y - f.y, 2) + pow(s.z - f.z, 2));
}