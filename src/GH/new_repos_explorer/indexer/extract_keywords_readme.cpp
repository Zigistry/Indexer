#include <string>
#include <vector>


void create_search_data(SQLite::Database& db, const RepoName& repo, RepoGitFolderHandler handler,
const std::string &description, const std::string &topics, const uint64_t row_id) {
    const std::string readme_content = handler.get_readme_content();
    const std::string sanitized_readme = remove_emojis(readme_content);
    SQLite::Statement add_readme_to_db(db, R"""(


        INSERT INTO repo_search
            (rowid, name, topics, description, readme)
        VALUES
            (?1, ?2, ?3, ?4, ?5);;


    )""");


    add_readme_to_db
}