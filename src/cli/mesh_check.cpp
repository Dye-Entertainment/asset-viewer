#include "common/mesh_report.h"

#include "compiled/warning_off.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include "compiled/warning_on.h"

namespace
{
constexpr size_t MAX_REPORTED_LOCATIONS = 1000;

void PrintUsage()
{
    std::cerr << "usage: mesh-check [-o report.json] [-strict] <file or folder>..." << std::endl;
}

void CollectFiles(const std::string &input, std::vector<std::string> &files)
{
    std::error_code error;
    if (std::filesystem::is_directory(input, error))
    {
        for (const auto &entry : std::filesystem::recursive_directory_iterator(input, error))
        {
            if (entry.is_regular_file() && viewer::IsMeshFile(entry.path().string()))
            {
                files.push_back(entry.path().string());
            }
        }
        return;
    }
    files.push_back(input);
}

void PrintReport(const nlohmann::json &file)
{
    std::cout << file["path"].get<std::string>() << ": " << file["status"].get<std::string>();
    if (file["status"] != "checked")
    {
        std::cout << " (" << file["message"].get<std::string>() << ")" << std::endl;
        return;
    }
    std::cout << ", " << file["vertices"] << " vertices, " << file["triangles"] << " triangles, "
              << file["errors"] << " errors, " << file["warnings"] << " warnings" << std::endl;
    for (const auto &issue : file["issues"])
    {
        std::cout << "  [" << issue["severity"].get<std::string>() << "] mesh " << issue["mesh"]
                  << " '" << issue["meshName"].get<std::string>() << "' primitive "
                  << issue["primitive"] << ": " << issue["type"].get<std::string>() << ": "
                  << issue["message"].get<std::string>() << std::endl;
    }
}
} // namespace

int main(const int argument_count, char **arguments)
{
    std::string output_path;
    Bool strict = false;
    std::vector<std::string> inputs;
    for (int index = 1; index < argument_count; ++index)
    {
        if (std::strcmp(arguments[index], "-o") == 0 && index + 1 < argument_count)
        {
            output_path = arguments[++index];
        }
        else if (std::strcmp(arguments[index], "-strict") == 0)
        {
            strict = true;
        }
        else if (arguments[index][0] == '-')
        {
            PrintUsage();
            return 2;
        }
        else
        {
            inputs.emplace_back(arguments[index]);
        }
    }
    if (inputs.empty())
    {
        PrintUsage();
        return 2;
    }

    std::vector<std::string> files;
    for (const auto &input : inputs)
    {
        CollectFiles(input, files);
    }
    std::sort(files.begin(), files.end());

    const resource::MeshCheckLimits limits;
    UInt64 errors = 0;
    UInt64 warnings = 0;
    nlohmann::json json_files = nlohmann::json::array();
    for (const auto &file : files)
    {
        const auto report = viewer::CheckMeshFile(file, limits);
        auto json = viewer::ToJson(report, MAX_REPORTED_LOCATIONS);
        PrintReport(json);
        errors += json["errors"].get<UInt64>();
        warnings += json["warnings"].get<UInt64>();
        json_files.push_back(std::move(json));
    }
    std::cout << files.size() << " files, " << errors << " errors, " << warnings << " warnings"
              << std::endl;

    if (!output_path.empty())
    {
        std::ofstream output(output_path);
        if (!output.is_open())
        {
            std::cerr << "failed to open " << output_path << std::endl;
            return 2;
        }
        const nlohmann::json json{
            {"files", json_files}, {"errors", errors}, {"warnings", warnings}, {"strict", strict}
        };
        output << json.dump(2) << std::endl;
    }

    return errors != 0 || (strict && warnings != 0) ? 1 : 0;
}
