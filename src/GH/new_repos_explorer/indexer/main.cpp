/*
 * Copyright (c) Rohan Vashisht 2026.
 * Please check LICENSE.txt and LICENSE-ADDITIONAL.txt for
 * further details.
 *
 * 
 * This is the indexer, it is responsible to
 * fetch and store the details of the repositories
 * discovered by the crawler.
 */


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

bool threat_detected(const RepoName& repo, const std::string& clone_dir) {
    RepoGitFolderHandler handler(repo, clone_dir);
    
    const std::string readme = handler.get_readme_content();
    
    if (!readme.empty()) {
        return !if_text_safe_or_not(readme);
    }

    return false;
}

void mark_in_database_for_manual_review(SQLite::Database& database, const RepoName& repo) {
    SQLite::Statement check_repo_in_repos_query(database, "INSERT INTO BANNED_REPOS values(?, ?, ?)");

    const time_t current_time = time(NULL);
    check_repo_in_repos_query.bind(1, repo.get_repo_id());
    check_repo_in_repos_query.bind(2, current_time);
    check_repo_in_repos_query.bind(3, "This repository was flagged by thread detection.");
}

void Index_repo(SQLite::Database& db, const RepoName& repo, RepoGitFolderHandler handler) {
    const auto info = fetch_repository_from_github();
    std::cout << info.dump() << std::endl;
    process_readme(db, repo, handler, description, topics, row_id);
    
}
int main()
{
    std::ifstream input_file("./tmp/github_every_repo_name_and_owner_name.txt");

    SQLite::Database db("./tmp/zigistry.db", SQLite::OPEN_READWRITE);

    SQLite::Statement check_repo_in_repos_query(db, "SELECT 1 FROM repos WHERE id = ? LIMIT 1");
    SQLite::Statement check_owner_in_banned_users_query(db, "SELECT 1 FROM banned_users WHERE id = ? LIMIT 1");

    std::vector<RepoName> repos_to_index;

    char line[500];

    while (input_file.getline(line, sizeof(line))) {
        const RepoName repo(line);

        check_repo_in_repos_query.bind(1, repo.get_repo_id());
        const bool repo_already_exists = check_repo_in_repos_query.executeStep();

        check_owner_in_banned_users_query.bind(1, repo.get_owner_id());
        const bool owner_is_banned = check_owner_in_banned_users_query.executeStep();

        if (repo_already_exists || owner_is_banned) {
            continue;
        }

        repos_to_index.push_back(repo);
    }

    #pragma omp parallel for num_threads(2)
    for (const RepoName& repo : repos_to_index) {
        std::string clone_dir = "./tmp/cloned_repos/" + repo.get_owner_id();
        RepoGitFolderHandler handler(repo, clone_dir);

        std::string license_type = handler.get_license_type();
        std::cout << "Repository " << repo.get_repo_name() << " has license: " << license_type << std::endl;

        if (threat_detected(repo, clone_dir)) {
            mark_in_database_for_manual_review(db, repo);
            return;
        }

        if (!handler.zig_is_used_in_the_repo()) {
            return;
        }

        Index_repo(handler);
    }

    return 0;
}
