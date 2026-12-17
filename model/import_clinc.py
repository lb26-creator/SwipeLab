# SPDX-License-Identifier: Apache-2.0
"""Offline preparer for CLINC150. Data attribution and scope in CLINC150.md."""
import argparse
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
import re

SOURCE_SHA256 = "36923c3705a59e08fe9c3883d8bc2dd966ef93e22cb78ac41171782a698d56e0"
OUTPUT_SHA256 = "5d712ab85da05b36d467bbaa6c1320c5aada2042a7233ed6d2356a16b557f76a"
# Limit topics to routine generic requests. Exclude account data, contact
# details, IDs, free-form messages, personal names, payroll and medical use.
ALLOWED = set("""
alarm are_you_a_bot book_flight book_hotel calendar calories cancel
car_rental carry_on change_accent change_language
change_speed change_volume cook_time date definition
distance do_you_have_pets exchange_rate find_phone flip_coin food_last
fun_fact gas gas_type goodbye greeting how_busy how_old_are_you
ingredient_substitution ingredients_list international_visa jump_start
last_maintenance lost_luggage maybe meal_suggestion meaning_of_life
measurement_conversion mpg next_holiday next_song no nutrition_info
oil_change_how oil_change_when order_status plug_type recipe
repeat reset_settings restaurant_suggestion roll_dice schedule_maintenance
shopping_list shopping_list_update smart_home spelling sync_device
tell_joke thank_you time timer timezone tire_change tire_pressure
traffic translate travel_suggestion weather what_are_your_hobbies
what_can_i_ask_you what_song where_are_you_from whisper_mode
who_do_you_work_for who_made_you yes
""".split())
EXPAND = {
    "what's": "what is", "i'm": "i am", "don't": "do not",
    "that's": "that is", "can't": "cannot", "i've": "i have",
    "you're": "you are", "let's": "let us", "i'll": "i will",
    "didn't": "did not", "when's": "when is", "how's": "how is",
    "there's": "there is", "where's": "where is", "isn't": "is not",
    "doesn't": "does not", "haven't": "have not", "aren't": "are not",
    "won't": "will not", "you've": "you have", "we're": "we are",
    "it'll": "it will", "it's": "it is", "who's": "who is"
}
REJECT = set("""
email address username called live street avenue boulevard lane road
zip postal myname password pin account card bank number school
doctors hospital joe john josh kevin james jude carl jean lebron
""".split())


def prepare(raw):
    if sha256(raw).hexdigest() != SOURCE_SHA256:
        raise ValueError("Unexpected source digest. Use the pinned unmodified bytes.")
    rows = json.loads(raw)["train"]
    if len(rows) != 15000:
        raise ValueError("Unexpected training split")
    unique = set()
    for sentence, intent in rows:
        if intent not in ALLOWED or not sentence.isascii():
            continue
        text = sentence.lower().strip().rstrip("!?.")
        if not re.fullmatch(r"[a-z' ,]+", text):
            continue
        text = " ".join(EXPAND.get(w, w) for w in text.replace(",", " ").split())
        if not re.fullmatch(r"[a-z]{1,24}( [a-z]{1,24}){1,23}", text):
            continue
        if REJECT.intersection(text.split()):
            continue
        unique.add(text)
    # Drop sentences containing rare words to reduce one-off identifiers
    # and spelling noise. Counts are document frequencies before this pass.
    freq = Counter(w for text in unique for w in set(text.split()))
    rows = [text for text in sorted(unique) if all(freq[w]>=3 for w in text.split())]
    output = ("\n".join(rows)+"\n").encode("ascii")
    if OUTPUT_SHA256 and sha256(output).hexdigest() != OUTPUT_SHA256:
        raise ValueError("Unexpected output digest")
    return output


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("data_full", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    result = prepare(args.data_full.read_bytes())
    with args.output.open("xb") as f:
        f.write(result)
    print(sha256(result).hexdigest(), len(result.splitlines()), "unique requests,",
          len(result.split()), "tokens,", len(set(result.split())), "spellings")
