#include <string>
#include <iostream>
#include <unicode/unistr.h>
#include <unicode/regex.h>

// I think, I'll just use fts search itself, after removing all
// the emoji's.
std::string remove_emojis(const std::string& input_text) {
    UErrorCode current_status = U_ZERO_ERROR;

    icu::UnicodeString text_as_utf8 = icu::UnicodeString::fromUTF8(input_text);
    icu::UnicodeString pattern = icu::UnicodeString::fromUTF8(
        "[\\p{Extended_Pictographic}\\p{Regional_Indicator}\\uFE0F\\u200D]+"
    );

    icu::RegexMatcher matcher(pattern, 0, current_status);
    if (U_FAILURE(current_status)) return input_text;

    matcher.reset(text_as_utf8);
    icu::UnicodeString cleaned = matcher.replaceAll("", current_status);

    if (U_FAILURE(current_status)) return input_text;

    std::string output_text;
    cleaned.toUTF8String(output_text);
    return output_text;
}
