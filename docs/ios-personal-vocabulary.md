# iPhone personal words experiment

Internal use only. Build 3 keeps the controls off. The Swift flag
`SWIPELAB_PERSONAL` enables a second, separate test build. Normal swipe,
tap and Pick testing should use the default build first.

## Session design

- An eligible ordinary field, such as a Notes body that permits correction, shows a **Words off** control. Tap it, spell
  a fictional word on the letter keys, tap **Add**, then **Done**. The draft
  is local to the panel. No reading from selected text, clipboard or history.
- Spell the same entry again and tap **Remove**. Hold a personal choice in
  Pick or invoke its accessibility action to remove that entry. A bundled
  spelling can remain available after removing the personal entry.
- **Off** revokes consent and clears the draft and all additions. A different
  field requires a new opt-in. No data is saved, uploaded or synchronised.
- Each field permits at most 32 distinct words, case insensitive, containing
  2–24 ASCII letters each, with at least two different letters. A failed add
  leaves the other entries intact.
- The adapter accepts a bounded list for this request only. An empty list
  takes the ordinary filtered route. A malformed or duplicate entry rejects
  the entire list. No shared native session exists. The host clears pending
  suggestions when the vocabulary changes. Swift strings are discarded with
  no guarantee of physical memory erasure.

An ordinary field must expose a stable document identifier, readable editor
state, nonsecure input, standard keyboard, ordinary correction and spelling
traits, and no declared content type. Hosts can omit sensitivity markers or
reuse document IDs incorrectly. Use synthetic entries only. Keep Full Access
off and stay in airplane mode for these checks.

## Reproduce

Use a clean checkout and a C++17 compiler. For the Swift checks use a Mac.

~~~sh
mkdir -p build
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -Icore core/swipe.cpp core/mobile_personal.cpp tests/mobile_personal.cpp -o build/mobile-personal
./build/mobile-personal
swiftc -swift-version 5 ios/Keyboard/SwipeEditor.swift ios/Keyboard/ChoicePolicy.swift ios/Keyboard/PersonalVocabulary.swift ios/Tests/Personal/main.swift -o build/personal-tests
./build/personal-tests
cd ios
xcodegen generate
xcodebuild -project SwipeLab.xcodeproj -scheme SwipeLab -configuration Debug \
  -destination 'generic/platform=iOS Simulator' -derivedDataPath /tmp/swipelab-personal \
  SWIFT_ACTIVE_COMPILATION_CONDITIONS=SWIPELAB_PERSONAL build
~~~

## Device checks before considering default activation

| Exercise | Required result |
|---|---|
| Default build | Personal row absent, ordinary Instant, Pick and taps still work. |
| Opt in, add Qivora, swipe Q-I-V-O-R-A in Pick | Draft stays outside host, one selection inserts once. |
| Duplicate, single-key, overlength and 33rd word | No partial addition or eviction. |
| Leave a choice visible, turn Off, then try the old choice | Draft and entries disappear. Old choice cannot edit. |
| Repeat across identical adjacent fields, cursor change, app switch, keyboard hide, rotation and background | Stale choices are invalid. Entries cannot travel between documents or survive suspension. |
| Password, URL, email, OTP, marked, unavailable or selected text | No draft, additions or personal results. Host may disallow the extension entirely. |
| VoiceOver, larger text and landscape | Labels, values, removal action and Off remain usable. Draft and choices vanish on revocation. |
| Remove an entry and repeat its swipe | No private influence. Literal entry remains available. |
| Correct a later word | No automatic changes to earlier text. |

Automated tests check editor state and labels. A device session is necessary
to evaluate access to actual controls, UIKit callbacks and host-specific behavior.
