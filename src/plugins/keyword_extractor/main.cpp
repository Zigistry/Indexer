#include "./stop_words.hh"
#include <iostream>
#include <string_view>

using namespace std;


#include <string>
#include <ranges>
#include <vector>

#include <re2/re2.h>

void only_keep_multi_linguistic_characters_from_string(std::string& text) {
    static const RE2 regex = RE2(R"([^\p{L}\p{M}])");

    if (!regex.ok()) {
        text = "";
        return;
    }

    RE2::GlobalReplace(&text, regex, " ");
}

void remove_code_blocks(std::string& text) {
    static const RE2 regex(R"((?s)```.*?```|~~~.*?~~~)");

    if (!regex.ok()) {
        text.clear();
        return;
    }

    RE2::GlobalReplace(&text, regex, " ");
}

void remove_extra_spaces_and_lower_text(std::string& text) {
    std::size_t read_pointer = 0;

    while (read_pointer < text.length() && text[read_pointer] == ' ') {
        read_pointer++;
    }

    std::size_t write_pointer = 0;
    bool previous_character_was_a_space = false;

    while (read_pointer < text.length()) {
        if (text[read_pointer] == ' ') {
            if (!previous_character_was_a_space) {
                text[write_pointer] = ' ';
                previous_character_was_a_space = true;
                write_pointer++;
            }
        } else {
            text[write_pointer] = tolower(text[read_pointer]);
            previous_character_was_a_space = false;
            write_pointer++;
        }

        read_pointer++;
    }

    if (write_pointer > 0 && text[write_pointer - 1] == ' ') {
        write_pointer--;
    }

    text.resize(write_pointer);
}

std::vector<std::string> remove_stop_words(std::string_view input_string) {
    std::unordered_set<std::string> seen;
    std::vector<std::string> words_to_take_from_readme;

    for (const auto word : std::views::split(input_string, ' ')) {
        std::string w(word.begin(), word.end());
        if (w.empty() || STOP_WORDS.contains(w) || seen.contains(w)) {
            continue;
        }
        words_to_take_from_readme.push_back(w);
        seen.insert(std::move(w));
    }

    return words_to_take_from_readme;
}


int main()
{
    std::string test_readme = R"""(
    
    # Zigistry

**A place where you can find all the libraries and programs that suit your Zig
lang needs.**

---

## Adding your repo to Zigistry:

Either on GitHub or on Codeberg:

Go to your Repository:

Add `zig-package` topic to it, if it is a Zig library. Or Add `zig`
topic to it, if it is a Zig application/program.

## Contribution:

- Feel free to create a Pull request, mention an issue or suggest any features
  that you want Zigistry should have or improve.

## Code of conduct:

- Zigistry follows the
  [Zig Code of Conduct](https://ziglang.org/code-of-conduct/)
    
    )""";

    remove_code_blocks(test_readme);
    only_keep_multi_linguistic_characters_from_string(test_readme);
    remove_extra_spaces_and_lower_text(test_readme);
    const auto res = remove_stop_words(test_readme);

    for(std::string x:res) {
    std::cout << "|" <<  x  << "|" << std::endl;
    }

    return 0;
}