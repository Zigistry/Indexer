#include <nlohmann/json.hpp>
#include <string>
#include <utilities.h>

nlohmann::json fetch_and_parse_build_zig_zon(const RepoName& repo,
    const std::string& default_branch_name);
