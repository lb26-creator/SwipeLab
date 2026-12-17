// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "seeds.h"
#include <fstream>
#include <string>
#include <stdexcept>

// Evaluation-only. Trainer never reads a test prompt. Compare complete
// prefix + target token sequences after case and punctuation normalization.
class TrainingText {
    std::string examples;
    static std::string normalize(std::string s) {
        std::string out=" ";
        for (char c:s) {
            if (c>='A' && c<='Z') c=char(c+32);
            if (c>='a' && c<='z') out+=c;
            else if (out.back()!=' ') out+=' ';
        }
        if (out.back()!=' ') out+=' ';
        return out;
    }
public:
    TrainingText() {
        for (auto path:{"model/dialogue.txt","model/work.txt"
#ifdef SWIPELAB_CLINC
                         ,"model/clinc.txt"
#endif
                       }) {
            std::ifstream in(path);
            if (!in) throw std::runtime_error("missing training data");
            for (std::string line;std::getline(in,line);) examples+=normalize(line)+"\n";
        }
        std::string sentence;
        for (char c:seeds::examples) {
            if (c=='.' || c=='?' || c=='!' || c==0) {
                examples+=normalize(sentence)+"\n";
                sentence.clear();
            } else sentence+=c;
        }
    }
    bool contains(const std::string& prefix,const std::string& word) const {
        return examples.find(normalize(prefix+" "+word))!=std::string::npos;
    }
};
