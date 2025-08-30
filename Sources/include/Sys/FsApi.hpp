#pragma once
#include <string>
#include <functional>

struct FsDirEntry {
    std::string name;      // Nom d'entrée (ex: "level1.lvl")
    bool        isRegular; // true si fichier régulier
    std::string stem;      // Nom sans extension (ex: "level1")
    std::string extension; // Extension avec le point (ex: ".lvl") ou "" si aucune
};

class FsApi {
public:
    // Retourne true si 'path' existe et est un dossier
    static bool ExistsDirectory(const std::string& path);

    // Crée (récursivement) le dossier 'path'. Retourne true si le dossier
    // existe à la fin (déjà présent ou nouvellement créé). Ignore si déjà existant.
    static bool CreateDirectory(std::string path);

    // Itère sur les entrées d'un dossier et appelle 'fn' pour chacune
    // (ne jette pas d'exception ; en cas d'erreur, n'appelle rien)
    static void ForEachEntry(const std::string& path,
                             const std::function<void(const FsDirEntry&)>& fn);

private:
    static inline void splitStemExt(const std::string& filename,
                                    std::string& stemOut,
                                    std::string& extOut) {
        // Trouve le dernier point qui n'est pas au début
        std::size_t pos = filename.rfind('.');
        if (pos != std::string::npos && pos != 0) {
            stemOut = filename.substr(0, pos);
            extOut  = filename.substr(pos);
        } else {
            stemOut = filename;
            extOut  = "";
        }
    }
};

#if defined(_WIN32) || defined(_WIN64) || defined(__WINDOWS__) || defined(__linux__)
// ===================== WINDOWS =====================
#include <filesystem>
namespace _fs_win {
    namespace fs = std::filesystem;
}

inline bool FsApi::ExistsDirectory(const std::string& path) {
    using namespace _fs_win;
    std::error_code ec;
    return fs::exists(path, ec) && fs::is_directory(path, ec);
}

inline bool FsApi::CreateDirectory(std::string path) {
    using namespace _fs_win;
    if (path.empty()) return false;
    std::error_code ec;

    // create_directories crée récursivement ; retourne false si déjà existant.
    fs::create_directories(path, ec);
    if (ec) {
        // Si erreur, peut-être que le dossier existe quand même :
        ec.clear();
        return fs::is_directory(path, ec) && !ec;
    }
    return true;
}

inline void FsApi::ForEachEntry(const std::string& path,
                                const std::function<void(const FsDirEntry&)>& fn) {
    using namespace _fs_win;
    std::error_code ec;
    if (!fs::exists(path, ec) || !fs::is_directory(path, ec)) return;

    for (const auto& entry : fs::directory_iterator(path, ec)) {
        if (ec) break;
        FsDirEntry out{};
        const auto p = entry.path();
        out.name      = p.filename().string();
        out.isRegular = entry.is_regular_file(ec);
        std::string stem = p.stem().string();
        std::string ext  = p.extension().string();
        out.stem      = std::move(stem);
        out.extension = std::move(ext);
        fn(out);
    }
}

#else
// ===================== CASIO / POSIX =====================
#include <gint/bfile.h>
#include <gint/fs.h>
#include <dirent.h>
#include <sys/stat.h>
#include <cstring>
#include <cstdlib>
#include <vector>

int fstat(int fd, struct stat *buf) {
    buf->st_mode = S_IFCHR;	/* Always pretend to be a tty */
    buf->st_blksize = 0;

    return 0;
}

inline bool FsApi::ExistsDirectory(const std::string& path) {
    struct stat sb{};
    if (stat(path.c_str(), &sb) != 0) return false;
    return S_ISDIR(sb.st_mode);
}


inline void _CreateDirectory(const char* path)
{
    uint16_t *fc = fs_path_normalize_fc(path);
    if (!fc) return;
    BFile_Create(fc, BFile_Folder, nullptr);
    free(fc);
}

inline bool FsApi::CreateDirectory(std::string path)
{
    if (path.empty()) return false;

    // Découper en segments (ignore les segments vides)
    std::vector<std::string> segs;
    segs.reserve(8);
    size_t start = 0;
    for (size_t i = 0; i < path.size(); ++i) {
        if (path[i] == '/') {
            if (i > start) segs.emplace_back(path.substr(start, i - start));
            start = i + 1;
        }
    }
    if (start < path.size()) segs.emplace_back(path.substr(start));

    // Rien à créer (ex: "/" ou "///")
    if (segs.empty()) return true;

    // Gérer le caractère absolu
    const bool is_abs = path.front() == '/';

    // Construire progressivement "acc" et créer chaque niveau
    std::string acc;
    acc.reserve(path.size());
    if (is_abs) acc.push_back('/');  // préserve le / initial

    for (const auto& seg : segs) {
        if (!acc.empty() && acc.back() != '/') acc.push_back('/');
        acc += seg;

        // Appel et vérification d'erreur à chaque niveau
        gint_world_switch(GINT_CALL(_CreateDirectory, (void*)acc.c_str()));
    }
    return true;
}


inline void FsApi::ForEachEntry(const std::string& path,
                                const std::function<void(const FsDirEntry&)>& fn) {
    if (!ExistsDirectory(path)) return;
    DIR* dir = opendir(path.c_str());
    if (!dir) return;

    struct dirent* ent = nullptr;
    while ((ent = readdir(dir)) != nullptr) {
        const char* n = ent->d_name;
        if (!n || (std::strcmp(n, ".") == 0) || (std::strcmp(n, "..") == 0)) continue;

        // Construit le chemin complet pour stat
        std::string full = path;
        if (!full.empty() && full.back() != '/') full.push_back('/');
        full += n;

        struct stat st{};
        bool isReg = false;
        if (stat(full.c_str(), &st) == 0) {
            isReg = S_ISREG(st.st_mode);
        }

        FsDirEntry out{};
        out.name = n;
        out.isRegular = isReg;
        splitStemExt(out.name, out.stem, out.extension);
        fn(out);
    }
    closedir(dir);
}
#endif
