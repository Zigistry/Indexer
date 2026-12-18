#include <fasttext/fasttext.h>
#include <string>
#include <vector>
#include <mutex>

bool if_text_safe_or_not(const std::string& input_text) {
    static fasttext::FastText model;
    static std::once_flag model_init;

    // Load the model only once.
    std::call_once(model_init, [] {
        model.loadModel("./tmp/model.bin");
    });

    std::vector<std::string> labels;
    std::vector<float> probabilities;

    model.predict(input_text, 1, labels, probabilities);

    if (labels.empty()) return false;


    return labels[0] == "__label__good";
}