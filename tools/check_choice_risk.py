"""Count first choices requiring confirmation on deliberately confusing gestures.

Run with Python 3, g++ and C++17 at the repository root. These prompts and
perturbations are synthetic, deliberately selected for collisions and not
suitable as an estimate of typing accuracy. No text or gesture trace is saved.
"""
from collections import Counter
from pathlib import Path
from tempfile import TemporaryDirectory
import os
import re
import subprocess

# Read the exact reviewed Swift terms rather than maintaining a second list.
policy = Path("ios/Keyboard/ChoicePolicy.swift").read_text()
terms = set(re.findall(r'"([a-z]+)"', policy.split("= [", 1)[1].split("]", 1)[0]))
if not terms:
    raise ValueError("Check the ChoicePolicy declaration")
source = Path("tests/coverage.cpp").read_text().split("int main(")[0]
source += r"""
int main() {
    std::mt19937 rng(999776);
    for (const char* word:{"duck","ducks","ship","ships","shirt","count","cook","ducking",
             "dock","ducked","bishop","pitch","pit","pass","passes","batches","batch",
             "docking","luck","lick"}) {
        for (int i=0;i<100;i++) {
            auto p=path(trace(word),&rng);
            char out[256]{};
            kb_rank(p.data(),int(p.size()/2),"",out,sizeof(out));
            auto first=std::string(out).substr(0,std::string(out).find('\n'));
            std::cout<<word<<"\t"<<first<<"\n";
        }
    }
}
"""

with TemporaryDirectory() as temp:
    work = Path(temp)
    driver = work / "driver.cpp"
    driver.write_text(source)
    executable = work / "probe"
    subprocess.run([os.environ.get("CXX", "g++"), "-O2", "-std=c++17", "-Icore",
                    "core/swipe.cpp", driver, "-o", executable], check=True)
    output = subprocess.check_output([executable], text=True).splitlines()

if len(output) != 2000:
    raise ValueError("Expected all 2,000 trials")
collisions = Counter()
for line in output:
    target, leader = line.split("\t")
    if leader.lower() in terms:
        collisions[target, leader] += 1
for (target, leader), count in collisions.most_common():
    print(f"{target} -> {leader}: {count}/100")
print(f"Exact choices requiring confirmation: {sum(collisions.values())}/{len(output)} synthetic gestures")
