#include <algorithm>
#include <array>
#include <cstdio>
#include <fstream>
#include <memory>
#include <httplib.h>
#include <iostream>
#include <nlohmann/json.hpp>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <SQLiteCpp/SQLiteCpp.h>
#include <utilities.h>
#include <string>
#include <vector>
#include <plugins/threat_detection/classifier.cpp>

class RepoName {
private:
    std::string platform_id;
    std::string owner_name;
    std::string repo_name;

public:
    RepoName(std::string repo_id){
        std::stringstream stream(repo_id);
        if (!std::getline(stream, platform_name, '/') ||
            !std::getline(stream, owner_name, '/') ||
            !std::getline(stream, repo_name)) {
            return;
        }

        std::ranges::transform(platform_id, platform_id.begin(), ::tolower);
        std::ranges::transform(owner_name, owner_name.begin(), ::tolower);
        std::ranges::transform(repo_name, repo_name.begin(), ::tolower);
    }

    std::string get_repo_id() const {
        return platform_id + "/" + owner_name + "/" + repo_name;
    }

    std::string get_repo_name() const {
        return repo_name;
    }

    std::string get_repo_url() const {
        return get_platform_url() + "/" + owner_name + "/" + repo_name;
    }

    std::string get_owner_id() const {
        return platform_id + "/" + owner_name;
    }

    std::string get_platform_id() const {
        return platform_id;
    }

    std::string get_owner_name() const {
        return owner_name;
    }

    std::string get_platform_name() const {
        if (platform_id == "gh") {
            return "github";
        }
        return "codeberg";
    }

    std::string get_platform_url() const {
        if (platform_id == "gh") {
            return "https://github.com";
        }
        return "https://codeberg.org";
    }
};

const std::vector<std::string> all_possible_readme_filenames = {
    "README.md",
    "README",
    "README.txt",
    "README.markdown",
    "README.rst",
    "Readme.md",
    "readme.md",
    "Readme",
    "readme",
    "Readme.txt",
    "readme.txt",
    "Readme.markdown",
    "readme.markdown",
    "Readme.rst",
    "readme.rst",
    "README.mdown",
    "README.mkdn",
    "README.mkd",
    "README.livemd",
    "Readme.mdown",
    "readme.mdown",
    "Readme.mkdn",
    "readme.mkdn",
    "Readme.mkd",
    "readme.mkd",
    "Readme.livemd",
    "readme.livemd",
    "README.adoc",
    "README.asciidoc",
    "README.org",
    "README.asc",
    "Readme.adoc",
    "readme.adoc",
    "Readme.asciidoc",
    "readme.asciidoc",
    "Readme.org",
    "readme.org",
    "Readme.asc",
    "readme.asc",
    "README.rdoc",
    "README.textile",
    "README.pod",
    "README.wiki",
    "README.mediawiki",
    "README.creole",
    "Readme.rdoc",
    "readme.rdoc",
    "Readme.textile",
    "readme.textile",
    "Readme.pod",
    "readme.pod",
    "Readme.wiki",
    "readme.wiki",
    "Readme.mediawiki",
    "readme.mediawiki",
    "Readme.creole",
    "readme.creole"
};

const std::vector<std::string> all_possible_license_filenames = {
    "LICENSE",
    "LICENSE.txt",
    "LICENSE.md",
    "COPYING",
    "COPYING.txt",
    "COPYING.md",
    "License",
    "license",
    "License.txt",
    "license.txt",
    "License.md",
    "license.md",
    "Copying",
    "copying",
    "Copying.txt",
    "copying.txt",
    "Copying.md",
    "copying.md",
    "LICENCE",
    "LICENCE.txt",
    "LICENCE.md",
    "Licence",
    "licence",
    "Licence.txt",
    "licence.txt",
    "Licence.md",
    "licence.md",
    "LICENSE.markdown",
    "LICENSE.rst",
    "COPYING.markdown",
    "COPYING.rst",
    "LICENCE.markdown",
    "LICENCE.rst",
    "license.markdown",
    "license.rst",
    "copying.markdown",
    "copying.rst",
    "licence.markdown",
    "licence.rst",
    "COPYING.LESSER",
    "COPYING.LIB",
    "LICENSE-MIT",
    "LICENSE-APACHE",
    "LICENSE.MIT",
    "LICENSE.APACHE",
    "COPYING.lesser",
    "copying.lesser",
    "license-mit",
    "license-apache",
    "UNLICENSE",
    "UNLICENSE.txt",
    "UNLICENSE.md",
    "COPYRIGHT",
    "COPYRIGHT.txt",
    "COPYRIGHT.md",
    "Unlicense",
    "unlicense",
    "unlicense.txt",
    "unlicense.md",
    "Copyright",
    "copyright",
    "copyright.txt",
    "copyright.md"
};

class RepoGitFolderHandler {
private:
    std::string clone_folder;

    static std::string run_command(const std::string& command_to_run) {
        FILE* terminal = popen(command_to_run.c_str(), "r");

        if (!terminal) return "";

        char buf[256];
        std::string terminal_output;

        while (fgets(buf, sizeof(buf), terminal)) {
            terminal_output += buf;
        }

        pclose(terminal);
        return terminal_output;
    }

    static std::string read_file(const std::string& file_path) {
        std::ifstream file(file_path);
        std::stringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }


public:
    RepoGitFolderHandler(const RepoName& repo, const std::string& folder)
        : clone_folder(folder) {

        std::string repo_url =
            repo.platform + "/" + repo.owner_name + "/" + repo.repo_name + ".git";

        run_command("git clone --depth 1 " + repo_url + " " + clone_folder);
    }

    std::string get_readme_content() {
        for (const std::string& name : all_possible_readme_filenames) {
            std::string content = read_file(clone_folder + "/" + name);

            if (!content.empty()) return content;
        }

        return "";
    }

    std::string get_license_type() {
        // I just used licensee cli tool.
        // I think determinig the license type is
        // much more than a for loop with an if condition.
        // need to think about this.
    }

    std::vector<std::string> get_all_tags() {
        std::string terminal_output = run_command(
            "git -C " + clone_folder + " tag"
        );

        std::istringstream terminal_output_stream(terminal_output);

        std::vector<std::string> tags;
        std::string tag;

        while (std::getline(terminal_output_stream, tag)) {
            if (!tag.empty()) tags.push_back(tag);
        }

        return tags;
    }

    std::string get_build_zig_zon_content() {
        return read_file(clone_folder + "/build.zig.zon");
    }
};

bool threat_detected(const RepoName& repo, const std::string& clone_dir) {
    RepoGitFolderHandler handler(repo, clone_dir);
    
    std::string readme = handler.get_readme_content();
    
    if (!readme.empty()) {
        return !if_text_safe_or_not(readme);
    }

    return false;
}

void mark_in_database_for_manual_review(SQLite::Database& database, const RepoName& repo);

void Index_repo(SQLite::Database& database, const RepoName& repo);

int main()
{
    std::ifstream input_file("./tmp/github_every_repo_name_and_owner_name.txt");

    SQLite::Database db("./tmp/zigistry.db", SQLite::OPEN_READWRITE);

    SQLite::Statement check_repo_in_repos_query(db, "SELECT 1 FROM repos WHERE id = ? LIMIT 1");
    SQLite::Statement check_owner_in_banned_users_query(db, "SELECT 1 FROM banned_users WHERE id = ? LIMIT 1");

    std::vector<RepoName> repos_to_index;

    char line[500];

    while (input_file.getline(line, sizeof(line))) {
        const auto raw_repo = std::string(line);
        const auto repo = split_repo_id_into_parts(raw_repo);

        check_repo_in_repos_query.bind(1, raw_repo);
        const bool repo_already_exists = check_repo_in_repos_query.executeStep();

        check_owner_in_banned_users_query.bind(1, repo.owner_name);
        const bool owner_is_banned = check_owner_in_banned_users_query.executeStep();

        if (repo_already_exists || owner_is_banned) {
            continue;
        }

        repos_to_index.push_back(repo);
    }

    #pragma omp parallel for num_threads(2)
    for (const RepoName& repo : repos_to_index) {
        std::string clone_dir = "./tmp/cloned_repos/" + repo.platform + "/" + repo.owner_name + "/" + repo.repo_name;
        RepoGitFolderHandler handler(repo, clone_dir);
        
        std::string license_type = handler.get_license_type();
        std::cout << "Repository " << repo.repo_name << " has license: " << license_type << std::endl;

        if (threat_detected(repo, clone_dir)) {
            mark_in_database_for_manual_review(db, repo);
        } else {
            Index_repo(db, repo);
        }
    }

    return 0;
}
