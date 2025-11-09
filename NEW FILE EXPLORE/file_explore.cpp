#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <map>
#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

namespace Colors {
    string NORMAL = "\033[0m";
    string ERROR_RED = "\033[31m";
    string SUCCESS_GREEN = "\033[32m";
    string WARNING_YELLOW = "\033[33m";
    string INFO_BLUE = "\033[34m";
    string HIGHLIGHT_MAGENTA = "\033[35m";
    string HEADER_CYAN = "\033[36m";
    string TEXT_WHITE = "\033[37m";
    string EMPHASIS = "\033[1m";

    string currentTheme = "classic";

    void applyTheme(const string &name) {
        if (name == "classic") {
            NORMAL = "\033[0m";
            ERROR_RED = "\033[31m";
            SUCCESS_GREEN = "\033[32m";
            WARNING_YELLOW = "\033[33m";
            INFO_BLUE = "\033[34m";
            HIGHLIGHT_MAGENTA = "\033[35m";
            HEADER_CYAN = "\033[36m";
            TEXT_WHITE = "\033[37m";
            EMPHASIS = "\033[1m";
        }
        else if (name == "coloc") {
            NORMAL = "\033[0m";
            ERROR_RED = "\033[38;5;203m";        // salmon
            SUCCESS_GREEN = "\033[38;5;120m";    // soft green
            WARNING_YELLOW = "\033[38;5;220m";   // warm yellow
            INFO_BLUE = "\033[38;5;111m";        // teal
            HIGHLIGHT_MAGENTA = "\033[38;5;140m"; // mauve
            HEADER_CYAN = "\033[38;5;81m";       // cyan-ish
            TEXT_WHITE = "\033[38;5;250m";       // light gray
            EMPHASIS = "\033[1m";
        }
        else if (name == "mono" || name == "monochrome") {
            NORMAL = "\033[0m";
            ERROR_RED = "\033[37m";
            SUCCESS_GREEN = "\033[37m";
            WARNING_YELLOW = "\033[37m";
            INFO_BLUE = "\033[37m";
            HIGHLIGHT_MAGENTA = "\033[1m";
            HEADER_CYAN = "\033[1m";
            TEXT_WHITE = "\033[37m";
            EMPHASIS = "\033[1m";
        }
        else {
            applyTheme("classic");
            return;
        }

        currentTheme = name;
    }

    string getCurrentTheme() { return currentTheme; }
}


class DirectoryNavigator {
private:
    string workingDir;
    vector<string> itemsList;
    
    string convertModeToPermissionString(mode_t fileMode) {
        string permStr = "";
        
        permStr += S_ISDIR(fileMode) ? "d" : (S_ISLNK(fileMode) ? "l" : "-");
        
        permStr += (fileMode & S_IRUSR) ? "r" : "-";
        permStr += (fileMode & S_IWUSR) ? "w" : "-";
        permStr += (fileMode & S_IXUSR) ? "x" : "-";
        
        permStr += (fileMode & S_IRGRP) ? "r" : "-";
        permStr += (fileMode & S_IWGRP) ? "w" : "-";
        permStr += (fileMode & S_IXGRP) ? "x" : "-";
        
        permStr += (fileMode & S_IROTH) ? "r" : "-";
        permStr += (fileMode & S_IWOTH) ? "w" : "-";
        permStr += (fileMode & S_IXOTH) ? "x" : "-";
        
        return permStr;
    }

    string convertBytesToReadable(off_t bytes) {
        const char* sizeUnits[] = {"B", "KB", "MB", "GB", "TB"};
        int unitIdx = 0;
        double size = bytes;
        
        while (size >= 1024 && unitIdx < 4) {
            size /= 1024;
            unitIdx++;
        }
        
        char outputBuffer[50];
        if (unitIdx == 0) {
            snprintf(outputBuffer, sizeof(outputBuffer), "%ld %s", bytes, sizeUnits[unitIdx]);
        } else {
            snprintf(outputBuffer, sizeof(outputBuffer), "%.2f %s", size, sizeUnits[unitIdx]);
        }
        return string(outputBuffer);
    }

    string formatModificationTime(time_t modTime) {
        char timeBuffer[100];
        struct tm* timeData = localtime(&modTime);
        strftime(timeBuffer, sizeof(timeBuffer), "%Y-%m-%d %H:%M:%S", timeData);
        return string(timeBuffer);
    }

public:
    DirectoryNavigator() {
        char currentWorkDir[1024];
        if (getcwd(currentWorkDir, sizeof(currentWorkDir)) != NULL) {
            workingDir = string(currentWorkDir);
        } else {
            workingDir = "/";
        }
    }
    
    void showDirectoryContents(bool detailedView = false) {
        itemsList.clear();
        DIR* directory = opendir(workingDir.c_str());
        
        if (directory == NULL) {
            cout << Colors::ERROR_RED << "Failed to access directory!" << Colors::NORMAL << endl;
            return;
        }
        
        struct dirent* dirEntry;
        vector<pair<string, bool>> fileEntries;
        
        while ((dirEntry = readdir(directory)) != NULL) {
            string itemName = dirEntry->d_name;
            string completePath = workingDir + "/" + itemName;
            struct stat itemStat;
            
            if (stat(completePath.c_str(), &itemStat) == 0) {
                bool isDirectory = S_ISDIR(itemStat.st_mode);
                fileEntries.push_back(make_pair(itemName, isDirectory));
            }
        }
        closedir(directory);
        
        sort(fileEntries.begin(), fileEntries.end(), [](const pair<string, bool>& x, const pair<string, bool>& y) {
            if (x.second != y.second) return x.second > y.second;
            return x.first < y.first;
        });
        
        cout << "\n" << Colors::EMPHASIS << Colors::HEADER_CYAN << "Working Directory: " << workingDir << Colors::NORMAL << "\n";
        cout << string(80, '=') << endl;
        
        if (detailedView) {
            cout << left << setw(12) << "Permissions" << setw(10) << "Owner" 
                 << setw(10) << "Group" << setw(12) << "Size" 
                 << setw(20) << "Modified" << "Name" << endl;
            cout << string(80, '-') << endl;
        }
        
        for (const auto& entry : fileEntries) {
            string itemName = entry.first;
            string completePath = workingDir + "/" + itemName;
            struct stat itemStat;
            
            if (stat(completePath.c_str(), &itemStat) == 0) {
                itemsList.push_back(itemName);
                
                if (detailedView) {
                    struct passwd* ownerInfo = getpwuid(itemStat.st_uid);
                    struct group* groupInfo = getgrgid(itemStat.st_gid);
                    string ownerName = ownerInfo ? ownerInfo->pw_name : to_string(itemStat.st_uid);
                    string groupName = groupInfo ? groupInfo->gr_name : to_string(itemStat.st_gid);
                    
                    cout << left << setw(12) << convertModeToPermissionString(itemStat.st_mode)
                         << setw(10) << ownerName
                         << setw(10) << groupName
                         << setw(12) << convertBytesToReadable(itemStat.st_size)
                         << setw(20) << formatModificationTime(itemStat.st_mtime);
                }
                
                if (S_ISDIR(itemStat.st_mode)) {
                    cout << Colors::INFO_BLUE << Colors::EMPHASIS << itemName << "/" << Colors::NORMAL << endl;
                } else if (itemStat.st_mode & S_IXUSR) {
                    cout << Colors::SUCCESS_GREEN << itemName << "*" << Colors::NORMAL << endl;
                } else {
                    cout << Colors::TEXT_WHITE << itemName << Colors::NORMAL << endl;
                }
            }
        }
        cout << "\nTotal items: " << itemsList.size() << endl;
    }
    
    void navigateToDirectory(const string& targetPath) {
        string destinationPath;
        
        if (targetPath == "..") {
            // Navigate to parent directory
            size_t lastSlashPos = workingDir.find_last_of('/');
            if (lastSlashPos != string::npos && lastSlashPos != 0) {
                destinationPath = workingDir.substr(0, lastSlashPos);
            } else {
                destinationPath = "/";
            }
        } else if (targetPath[0] == '/') {
            destinationPath = targetPath;
        } else {
            destinationPath = workingDir + "/" + targetPath;
        }
        
        struct stat pathInfo;
        if (stat(destinationPath.c_str(), &pathInfo) == 0 && S_ISDIR(pathInfo.st_mode)) {
            workingDir = destinationPath;
            if (chdir(workingDir.c_str()) == 0) {
                cout << Colors::SUCCESS_GREEN << "Successfully changed to: " << workingDir << Colors::NORMAL << endl;
            } else {
                cout << Colors::ERROR_RED << "Failed to access directory!" << Colors::NORMAL << endl;
            }
        } else {
            cout << Colors::ERROR_RED << "Directory not found!" << Colors::NORMAL << endl;
        }
    }
    
    string getWorkingDirectory() const {
        return workingDir;
    }
    
    void generateNewFile(const string& fileName) {
        string completePath = workingDir + "/" + fileName;
        ofstream newFile(completePath);
        
        if (newFile.is_open()) {
            newFile.close();
            cout << Colors::SUCCESS_GREEN << "File created: " << fileName << Colors::NORMAL << endl;
        } else {
            cout << Colors::ERROR_RED << "File creation failed!" << Colors::NORMAL << endl;
        }
    }
    
    void generateNewDirectory(const string& dirName) {
        string completePath = workingDir + "/" + dirName;
        
        if (mkdir(completePath.c_str(), 0755) == 0) {
            cout << Colors::SUCCESS_GREEN << "Directory created: " << dirName << Colors::NORMAL << endl;
        } else {
            cout << Colors::ERROR_RED << "Directory creation failed!" << Colors::NORMAL << endl;
        }
    }

    void removeItem(const string& itemName) {
        string completePath = workingDir + "/" + itemName;
        struct stat itemInfo;
        
        if (stat(completePath.c_str(), &itemInfo) != 0) {
            cout << Colors::ERROR_RED << "Item does not exist!" << Colors::NORMAL << endl;
            return;
        }
        
        if (S_ISDIR(itemInfo.st_mode)) {
            if (rmdir(completePath.c_str()) == 0) {
                cout << Colors::SUCCESS_GREEN << "Directory removed: " << itemName << Colors::NORMAL << endl;
            } else {
                cout << Colors::WARNING_YELLOW << "Directory not empty. Remove all contents? (yes/no): " << Colors::NORMAL;
                string userConfirm;
                getline(cin, userConfirm);
                
                if (userConfirm == "yes") {
                    if (recursiveDirectoryRemoval(completePath)) {
                        cout << Colors::SUCCESS_GREEN << "Directory and contents removed: " << itemName << Colors::NORMAL << endl;
                    } else {
                        cout << Colors::ERROR_RED << "Failed to remove directory!" << Colors::NORMAL << endl;
                    }
                } else {
                    cout << Colors::WARNING_YELLOW << "Operation aborted." << Colors::NORMAL << endl;
                }
            }
        } else {
            if (unlink(completePath.c_str()) == 0) {
                cout << Colors::SUCCESS_GREEN << "File removed: " << itemName << Colors::NORMAL << endl;
            } else {
                cout << Colors::ERROR_RED << "Failed to remove file!" << Colors::NORMAL << endl;
            }
        }
    }
    
    bool performFileCopy(const string& source, const string& destination) {
        ifstream sourceFile(source, ios::binary);
        if (!sourceFile.is_open()) {
            return false;
        }
        
        ofstream destFile(destination, ios::binary);
        if (!destFile.is_open()) {
            sourceFile.close();
            return false;
        }
        
        destFile << sourceFile.rdbuf();
        sourceFile.close();
        destFile.close();
        
        struct stat sourceInfo;
        if (stat(source.c_str(), &sourceInfo) == 0) {
            chmod(destination.c_str(), sourceInfo.st_mode);
        }
        
        return true;
    }

    bool recursiveDirectoryCopy(const string& source, const string& destination) {
        struct stat sourceInfo;
        if (stat(source.c_str(), &sourceInfo) != 0) {
            return false;
        }
        if (mkdir(destination.c_str(), sourceInfo.st_mode) != 0) {
            return false;
        }
        
        DIR* directory = opendir(source.c_str());
        if (directory == NULL) {
            return false;
        }
        
        struct dirent* dirEntry;
        bool operationSuccess = true;
        
        while ((dirEntry = readdir(directory)) != NULL) {
            string itemName = dirEntry->d_name;
            
            if (itemName == "." || itemName == "..") continue;
            
            string sourceItemPath = source + "/" + itemName;
            string destItemPath = destination + "/" + itemName;
            
            struct stat itemInfo;
            if (stat(sourceItemPath.c_str(), &itemInfo) == 0) {
                if (S_ISDIR(itemInfo.st_mode)) {
                    if (!recursiveDirectoryCopy(sourceItemPath, destItemPath)) {
                        operationSuccess = false;
                        break;
                    }
                } else {
                    if (!performFileCopy(sourceItemPath, destItemPath)) {
                        operationSuccess = false;
                        break;
                    }
                }
            }
        }
        
        closedir(directory);
        return operationSuccess;
    }
    
    void duplicateItem(const string& sourceName, const string& destName) {
        string sourcePath = workingDir + "/" + sourceName;
        string destPath;
        
        if (destName[0] == '/') {
            destPath = destName;
        } else {
            destPath = workingDir + "/" + destName;
        }
        
        struct stat sourceInfo;
        if (stat(sourcePath.c_str(), &sourceInfo) != 0) {
            cout << Colors::ERROR_RED << "Source not found!" << Colors::NORMAL << endl;
            return;
        }
        
        if (S_ISDIR(sourceInfo.st_mode)) {
            cout << Colors::WARNING_YELLOW << "Copying directory recursively..." << Colors::NORMAL << endl;
            if (recursiveDirectoryCopy(sourcePath, destPath)) {
                cout << Colors::SUCCESS_GREEN << "Directory copied from " << sourceName << " to " << destName << Colors::NORMAL << endl;
            } else {
                cout << Colors::ERROR_RED << "Directory copy failed!" << Colors::NORMAL << endl;
            }
        } else {
            if (performFileCopy(sourcePath, destPath)) {
                cout << Colors::SUCCESS_GREEN << "File copied from " << sourceName << " to " << destName << Colors::NORMAL << endl;
            } else {
                cout << Colors::ERROR_RED << "File copy failed!" << Colors::NORMAL << endl;
            }
        }
    }
    
    bool recursiveDirectoryRemoval(const string& dirPath) {
        DIR* directory = opendir(dirPath.c_str());
        if (directory == NULL) {
            return false;
        }
        
        struct dirent* dirEntry;
        bool operationSuccess = true;
        
        while ((dirEntry = readdir(directory)) != NULL) {
            string itemName = dirEntry->d_name;
            
            if (itemName == "." || itemName == "..") continue;
            
            string itemPath = dirPath + "/" + itemName;
            struct stat itemInfo;
            
            if (stat(itemPath.c_str(), &itemInfo) == 0) {
                if (S_ISDIR(itemInfo.st_mode)) {
                    if (!recursiveDirectoryRemoval(itemPath)) {
                        operationSuccess = false;
                        break;
                    }
                } else {
                    if (unlink(itemPath.c_str()) != 0) {
                        operationSuccess = false;
                        break;
                    }
                }
            }
        }
        
        closedir(directory);

        if (operationSuccess && rmdir(dirPath.c_str()) != 0) {
            operationSuccess = false;
        }
        
        return operationSuccess;
    }
    
    void relocateItem(const string& sourceName, const string& destName) {
        string sourcePath = workingDir + "/" + sourceName;
        string destPath;
        
        if (destName[0] == '/') {
            destPath = destName;
        } else {
            destPath = workingDir + "/" + destName;
        }
        
        struct stat sourceInfo;
        if (stat(sourcePath.c_str(), &sourceInfo) != 0) {
            cout << Colors::ERROR_RED << "Source not found!" << Colors::NORMAL << endl;
            return;
        }

        struct stat destInfo;
        if (stat(destPath.c_str(), &destInfo) == 0) {
            if (S_ISDIR(destInfo.st_mode)) {
                // Move inside destination directory
                string baseSourceName = sourceName;
                size_t slashPosition = sourceName.find_last_of('/');
                if (slashPosition != string::npos) {
                    baseSourceName = sourceName.substr(slashPosition + 1);
                }
                destPath = destPath + "/" + baseSourceName;

                if (stat(destPath.c_str(), &destInfo) == 0) {
                    cout << Colors::ERROR_RED << "'" << baseSourceName << "' already exists in destination!" << Colors::NORMAL << endl;
                    return;
                }
            } else {
                cout << Colors::ERROR_RED << "Destination exists as file!" << Colors::NORMAL << endl;
                return;
            }
        }
        
        if (rename(sourcePath.c_str(), destPath.c_str()) == 0) {
            if (S_ISDIR(sourceInfo.st_mode)) {
                cout << Colors::SUCCESS_GREEN << "Directory moved to " << destPath << Colors::NORMAL << endl;
            } else {
                cout << Colors::SUCCESS_GREEN << "File moved to " << destPath << Colors::NORMAL << endl;
            }
        } else {
            cout << Colors::WARNING_YELLOW << "Cross-filesystem detected, copying then removing..." << Colors::NORMAL << endl;
            
            if (S_ISDIR(sourceInfo.st_mode)) {
                if (recursiveDirectoryCopy(sourcePath, destPath)) {
                    if (recursiveDirectoryRemoval(sourcePath)) {
                        cout << Colors::SUCCESS_GREEN << "Directory moved to " << destPath << Colors::NORMAL << endl;
                    } else {
                        cout << Colors::ERROR_RED << "Copied but failed to remove source!" << Colors::NORMAL << endl;
                    }
                } else {
                    cout << Colors::ERROR_RED << "Move operation failed!" << Colors::NORMAL << endl;
                }
            } else {
                if (performFileCopy(sourcePath, destPath)) {
                    if (unlink(sourcePath.c_str()) == 0) {
                        cout << Colors::SUCCESS_GREEN << "File moved to " << destPath << Colors::NORMAL << endl;
                    } else {
                        cout << Colors::ERROR_RED << "Copied but failed to remove source!" << Colors::NORMAL << endl;
                    }
                } else {
                    cout << Colors::ERROR_RED << "Move operation failed!" << Colors::NORMAL << endl;
                }
            }
        }
    }
    
    void renameExistingItem(const string& currentName, const string& newName) {
        string currentPath = workingDir + "/" + currentName;
        string newPath = workingDir + "/" + newName;
        
        struct stat sourceInfo;
        if (stat(currentPath.c_str(), &sourceInfo) != 0) {
            cout << Colors::ERROR_RED << "Item not found!" << Colors::NORMAL << endl;
            return;
        }
        
        struct stat destInfo;
        if (stat(newPath.c_str(), &destInfo) == 0) {
            cout << Colors::ERROR_RED << "Item named '" << newName << "' already exists!" << Colors::NORMAL << endl;
            return;
        }
        
        if (rename(currentPath.c_str(), newPath.c_str()) == 0) {
            if (S_ISDIR(sourceInfo.st_mode)) {
                cout << Colors::SUCCESS_GREEN << "Directory renamed: '" << currentName << "' → '" << newName << "'" << Colors::NORMAL << endl;
            } else {
                cout << Colors::SUCCESS_GREEN << "File renamed: '" << currentName << "' → '" << newName << "'" << Colors::NORMAL << endl;
            }
        } else {
            cout << Colors::ERROR_RED << "Rename operation failed!" << Colors::NORMAL << endl;
        }
    }
    
    /* Search for files matching pattern */
    void findMatchingFiles(const string& searchPattern, const string& searchBase = "") {
        string basePath = searchBase.empty() ? workingDir : searchBase;
        vector<string> matchResults;
        performRecursiveSearch(basePath, searchPattern, matchResults);
        
        if (matchResults.empty()) {
            cout << Colors::WARNING_YELLOW << "No matches found for: " << searchPattern << Colors::NORMAL << endl;
        } else {
            cout << Colors::SUCCESS_GREEN << "\nSearch results for '" << searchPattern << "':" << Colors::NORMAL << endl;
            cout << string(80, '-') << endl;
            for (const auto& result : matchResults) {
                cout << result << endl;
            }
            cout << "\nTotal matches: " << matchResults.size() << endl;
        }
    }
    
    void performRecursiveSearch(const string& dirPath, const string& searchPattern, vector<string>& results) {
        DIR* directory = opendir(dirPath.c_str());
        if (directory == NULL) return;
        
        struct dirent* dirEntry;
        while ((dirEntry = readdir(directory)) != NULL) {
            string itemName = dirEntry->d_name;
            
            if (itemName == "." || itemName == "..") continue;
            
            string itemPath = dirPath + "/" + itemName;
            struct stat itemInfo;
            
            if (stat(itemPath.c_str(), &itemInfo) == 0) {
                // Case-insensitive match check
                string lowerItemName = itemName;
                string lowerPattern = searchPattern;
                transform(lowerItemName.begin(), lowerItemName.end(), lowerItemName.begin(), ::tolower);
                transform(lowerPattern.begin(), lowerPattern.end(), lowerPattern.begin(), ::tolower);
                
                if (lowerItemName.find(lowerPattern) != string::npos) {
                    if (S_ISDIR(itemInfo.st_mode)) {
                        results.push_back(itemPath + "/");
                    } else {
                        results.push_back(itemPath);
                    }
                }
                
                // Continue searching in subdirectories
                if (S_ISDIR(itemInfo.st_mode)) {
                    performRecursiveSearch(itemPath, searchPattern, results);
                }
            }
        }
        closedir(directory);
    }
    
    /* Display file permissions and metadata */
    void displayItemPermissions(const string& itemName) {
        string itemPath = workingDir + "/" + itemName;
        struct stat itemInfo;
        
        if (stat(itemPath.c_str(), &itemInfo) != 0) {
            cout << Colors::ERROR_RED << "Item not found!" << Colors::NORMAL << endl;
            return;
        }
        
        cout << "\n" << Colors::EMPHASIS << "Permissions for: " << itemName << Colors::NORMAL << endl;
        cout << string(50, '=') << endl;
        cout << "Permissions: " << convertModeToPermissionString(itemInfo.st_mode) << endl;
        cout << "Octal: " << oct << (itemInfo.st_mode & 0777) << dec << endl;
        
        struct passwd* ownerInfo = getpwuid(itemInfo.st_uid);
        struct group* groupInfo = getgrgid(itemInfo.st_gid);
        cout << "Owner: " << (ownerInfo ? ownerInfo->pw_name : to_string(itemInfo.st_uid)) << endl;
        cout << "Group: " << (groupInfo ? groupInfo->gr_name : to_string(itemInfo.st_gid)) << endl;
        cout << "Size: " << convertBytesToReadable(itemInfo.st_size) << endl;
        cout << "Last Modified: " << formatModificationTime(itemInfo.st_mtime) << endl;
    }
    
    void modifyItemPermissions(const string& itemName, const string& permissionValue) {
        string itemPath = workingDir + "/" + itemName;
        mode_t newMode;
        
        // Parse octal permission string
        try {
            newMode = stoi(permissionValue, nullptr, 8);
        } catch (...) {
            cout << Colors::ERROR_RED << "Invalid permission format! Use octal (e.g., 755)" << Colors::NORMAL << endl;
            return;
        }
        
        if (chmod(itemPath.c_str(), newMode) == 0) {
            cout << Colors::SUCCESS_GREEN << "Permissions updated for " << itemName << Colors::NORMAL << endl;
        } else {
            cout << Colors::ERROR_RED << "Permission change failed!" << Colors::NORMAL << endl;
        }
    }
    
    void modifyItemOwnership(const string& itemName, const string& ownerName, const string& groupName = "") {
        string itemPath = workingDir + "/" + itemName;
        uid_t newUid = -1;
        gid_t newGid = -1;
        
        // Resolve owner username to UID
        if (!ownerName.empty()) {
            struct passwd* ownerInfo = getpwnam(ownerName.c_str());
            if (ownerInfo != NULL) {
                newUid = ownerInfo->pw_uid;
            } else {
                cout << Colors::ERROR_RED << "Invalid owner username!" << Colors::NORMAL << endl;
                return;
            }
        }
        
        // Resolve group name to GID
        if (!groupName.empty()) {
            struct group* groupInfo = getgrnam(groupName.c_str());
            if (groupInfo != NULL) {
                newGid = groupInfo->gr_gid;
            } else {
                cout << Colors::ERROR_RED << "Invalid group name!" << Colors::NORMAL << endl;
                return;
            }
        }
        
        if (chown(itemPath.c_str(), newUid, newGid) == 0) {
            cout << Colors::SUCCESS_GREEN << "Ownership updated for " << itemName << Colors::NORMAL << endl;
        } else {
            cout << Colors::ERROR_RED << "Ownership change failed! (May need root)" << Colors::NORMAL << endl;
        }
    }
};


/* Display interactive menu interface */
void renderApplicationMenu(const string& currentLocation) {
    cout << "\n" << Colors::EMPHASIS << Colors::HEADER_CYAN << "┌────────────────────────────────────────────────────────┐" << Colors::NORMAL << endl;
    cout << Colors::EMPHASIS << Colors::HEADER_CYAN << "│       DIRECTORY NAVIGATOR - File System Manager       │" << Colors::NORMAL << endl;
    cout << Colors::EMPHASIS << Colors::HEADER_CYAN << "└────────────────────────────────────────────────────────┘" << Colors::NORMAL << endl;
    cout << Colors::EMPHASIS << Colors::HIGHLIGHT_MAGENTA << "  Location: " << Colors::NORMAL << Colors::SUCCESS_GREEN << currentLocation << Colors::NORMAL << endl;
    cout << Colors::EMPHASIS << Colors::HEADER_CYAN << "  Theme: " << Colors::NORMAL << Colors::TEXT_WHITE << Colors::EMPHASIS << Colors::getCurrentTheme() << Colors::NORMAL << endl;
    cout << string(58, '=') << endl;
    
    cout << "\n" << Colors::EMPHASIS << Colors::WARNING_YELLOW << "📂 Directory Operations:" << Colors::NORMAL << endl;
    cout << "  " << Colors::HEADER_CYAN << "1." << Colors::NORMAL << "  📋 Show items (basic)" << endl;
    cout << "  " << Colors::HEADER_CYAN << "2." << Colors::NORMAL << "  📊 Show items (detailed)" << endl;
    cout << "  " << Colors::HEADER_CYAN << "3." << Colors::NORMAL << "  🔄 Navigate to directory" << endl;
    cout << "  " << Colors::HEADER_CYAN << "4." << Colors::NORMAL << "  ⬆️  Back to parent" << endl;
    
    cout << "\n" << Colors::EMPHASIS << Colors::WARNING_YELLOW << "📁 Item Management:" << Colors::NORMAL << endl;
    cout << "  " << Colors::HEADER_CYAN << "5." << Colors::NORMAL << "  ➕ Generate new file" << endl;
    cout << "  " << Colors::HEADER_CYAN << "6." << Colors::NORMAL << "  📁 Generate new directory" << endl;
    cout << "  " << Colors::HEADER_CYAN << "7." << Colors::NORMAL << "  🗑️  Remove item" << endl;
    cout << "  " << Colors::HEADER_CYAN << "8." << Colors::NORMAL << "  📄 Duplicate item" << endl;
    cout << "  " << Colors::HEADER_CYAN << "9." << Colors::NORMAL << "  📦 Relocate item" << endl;
    cout << "  " << Colors::HEADER_CYAN << "10." << Colors::NORMAL << " ✏️  Rename item" << endl;
    
    cout << "\n" << Colors::EMPHASIS << Colors::WARNING_YELLOW << "🔍 Advanced Features:" << Colors::NORMAL << endl;
    cout << "  " << Colors::HEADER_CYAN << "11." << Colors::NORMAL << " 🔎 Find matching items" << endl;
    
    cout << "\n" << Colors::EMPHASIS << Colors::WARNING_YELLOW << "🔐 Access Control:" << Colors::NORMAL << endl;
    cout << "  " << Colors::HEADER_CYAN << "12." << Colors::NORMAL << " 👁️  Show permissions" << endl;
    cout << "  " << Colors::HEADER_CYAN << "13." << Colors::NORMAL << " 🔧 Modify permissions" << endl;
    cout << "  " << Colors::HEADER_CYAN << "14." << Colors::NORMAL << " 👤 Modify ownership" << endl;
    
    cout << "\n" << Colors::EMPHASIS << Colors::WARNING_YELLOW << "⚙️  System:" << Colors::NORMAL << endl;
    cout << "  " << Colors::HEADER_CYAN << "15." << Colors::NORMAL << " 📍 Show current location" << endl;
    cout << "  " << Colors::HEADER_CYAN << "16." << Colors::NORMAL << " 🎨 Change color theme" << endl;
    cout << "  " << Colors::ERROR_RED << "0." << Colors::NORMAL << "  ❌ Terminate program" << endl;
    
    cout << "\n" << string(58, '-') << endl;
}

int main() {
    DirectoryNavigator navigator;
    int userChoice;
    string param1, param2, param3;

#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            SetConsoleMode(hOut, dwMode);
        }
    }
#endif

    Colors::applyTheme("coloc");
    cout << "\n" << string(60, '=') << endl;
    cout << Colors::EMPHASIS << Colors::HEADER_CYAN << "                 🚀 DIRECTORY NAVIGATOR 🚀                  " << Colors::NORMAL << endl;
    cout << Colors::EMPHASIS << Colors::SUCCESS_GREEN << "         Advanced Linux File System Management Tool         " << Colors::NORMAL << endl;
    cout << string(60, '=') << endl;
    cout << Colors::WARNING_YELLOW << "           Developed with C++ | Linux Platform              " << Colors::NORMAL << endl;
    cout << Colors::HIGHLIGHT_MAGENTA << "                    Academic Project 2025                   " << Colors::NORMAL << endl;
    cout << string(60, '=') << endl;
    
    while (true) {
        renderApplicationMenu(navigator.getWorkingDirectory());
        cout << Colors::EMPHASIS << Colors::WARNING_YELLOW << "➤ Select option: " << Colors::NORMAL;
        cin >> userChoice;
        cin.ignore(); // Clear input buffer
        
        switch (userChoice) {
            case 1:
                navigator.showDirectoryContents(false);
                break;
                
            case 2:
                navigator.showDirectoryContents(true);
                break;
                
            case 3:
                cout << "Specify directory path: ";
                getline(cin, param1);
                navigator.navigateToDirectory(param1);
                break;
                
            case 4:
                navigator.navigateToDirectory("..");
                break;
                
            case 5:
                cout << "Specify file name: ";
                getline(cin, param1);
                navigator.generateNewFile(param1);
                break;
                
            case 6:
                cout << "Specify directory name: ";
                getline(cin, param1);
                navigator.generateNewDirectory(param1);
                break;
                
            case 7:
                cout << "Specify item to remove: ";
                getline(cin, param1);
                cout << Colors::ERROR_RED << "Confirm removal? (yes/no): " << Colors::NORMAL;
                getline(cin, param2);
                if (param2 == "yes") {
                    navigator.removeItem(param1);
                } else {
                    cout << "Operation aborted." << endl;
                }
                break;
                
            case 8:
                cout << "Specify source item: ";
                getline(cin, param1);
                cout << "Specify destination: ";
                getline(cin, param2);
                cout << Colors::WARNING_YELLOW << "Duplicating " << param1 << " → " << param2 << "..." << Colors::NORMAL << endl;
                navigator.duplicateItem(param1, param2);
                break;
                
            case 9:
                cout << "Specify source item: ";
                getline(cin, param1);
                cout << "Specify destination (e.g., /home/user/Documents): ";
                getline(cin, param2);
                cout << Colors::WARNING_YELLOW << "Relocating " << param1 << " → " << param2 << "..." << Colors::NORMAL << endl;
                navigator.relocateItem(param1, param2);
                break;
                
            case 10:
                cout << "Specify current name: ";
                getline(cin, param1);
                cout << "Specify new name: ";
                getline(cin, param2);
                navigator.renameExistingItem(param1, param2);
                break;
                
            case 11:
                cout << "Specify search pattern: ";
                getline(cin, param1);
                navigator.findMatchingFiles(param1);
                break;
                
            case 12:
                cout << "Specify item name: ";
                getline(cin, param1);
                navigator.displayItemPermissions(param1);
                break;
                
            case 13:
                cout << "Specify item name: ";
                getline(cin, param1);
                cout << "Specify permissions (octal format, e.g., 755): ";
                getline(cin, param2);
                navigator.modifyItemPermissions(param1, param2);
                break;
                
            case 14:
                cout << "Specify item name: ";
                getline(cin, param1);
                cout << "Specify owner: ";
                getline(cin, param2);
                cout << "Specify group (optional): ";
                getline(cin, param3);
                navigator.modifyItemOwnership(param1, param2, param3);
                break;
                
            case 15:
                cout << Colors::HEADER_CYAN << "Current location: " << navigator.getWorkingDirectory() << Colors::NORMAL << endl;
                break;

            case 16: {
                cout << "Available themes:\n";
                cout << "  1) classic\n";
                cout << "  2) coloc\n";
                cout << "  3) monochrome\n";
                cout << "Choose theme name (type 'classic', 'coloc' or 'monochrome'): ";
                string themeChoice;
                getline(cin, themeChoice);
                if (themeChoice.empty()) {
                    cout << Colors::WARNING_YELLOW << "No selection made. Keeping theme: " << Colors::getCurrentTheme() << Colors::NORMAL << endl;
                } else {
                    Colors::applyTheme(themeChoice);
                    cout << Colors::SUCCESS_GREEN << "Theme changed to: " << Colors::getCurrentTheme() << Colors::NORMAL << endl;
                }
                break;
            }
                
            case 0:
                cout << "\n" << string(60, '=') << endl;
                cout << Colors::EMPHASIS << Colors::SUCCESS_GREEN << "      ✨ Thank you for using Directory Navigator! ✨      " << Colors::NORMAL << endl;
                cout << Colors::HEADER_CYAN << "                Goodbye and stay productive! 👋             " << Colors::NORMAL << endl;
                cout << string(60, '=') << endl;
                return 0;
                
            default:
                cout << Colors::ERROR_RED << "❌ Invalid option! Please choose between 0-15." << Colors::NORMAL << endl;
        }
        
        cout << "\n" << Colors::EMPHASIS << Colors::HEADER_CYAN << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━" << Colors::NORMAL << endl;
        cout << Colors::WARNING_YELLOW << "Press Enter to proceed..." << Colors::NORMAL;
        cin.get();
    }
    
    return 0;
}