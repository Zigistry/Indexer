#include <string>
#include <vector>


void process_readme(SQLite::Database& db, const RepoName& repo, RepoGitFolderHandler handler,
const std::string &description, const std::string &topics, const uint64_t row_id) {
    const std::string readme_content = handler.get_readme_content();
    const std::string sanitized_readme = remove_emojis(readme_content);
    SQLite::Statement add_readme_to_db(db, R"""(


        -- Although, I really don't require
        -- replace, because this is a new repo.

        INSERT OR REPLACE INTO repo_search
            (rowid, name, topics, description, readme)
        SELECT
            search_id,
            ?2,
            ?3,
            description,
            ?4
        FROM repos
        WHERE id = ?1;


    )""");

    add_readme_to_db
}