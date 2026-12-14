# First pilot

## What stays free

The basic keyboard should work offline, without an account or purchase. This includes tap and swipe input, context scoring, manual alternatives, word locking, explicit undo, personal vocabulary, blocking and resetting learned preferences. Some of these are roadmap items. The current implementation is listed in the root README.

An earlier word may only change after a deliberate edit by the writer. Treat automatic changes as a release blocker. Do not retain typed messages, continuously record gestures, read contacts or send text to a service. Keep the normal typing experience free of ads, signup prompts, payment UI and upgrade reminders.

## Pilot protocol

1. Compile both native targets and try the supplied synthetic sentences in the practice apps, then in a plain text editor. Keep the system keyboard available for switching back.
2. Compare the same prompted phrases with the stock keyboard. For each target, record the first candidate, final word, manual corrections and any later change. A screen recording is optional and should contain only the synthetic test. No recording is needed in normal use.
3. Try each target in at least five different sentences, including contexts that need the competing word. Change the order between rounds. Test normal speed and one-handed use. Separate first-time testers and phrases from training data before reporting any accuracy.
4. Test moving the cursor and changing fields while choices are visible. Try switching keyboards, rotating, changing font sizes, using a screen reader and entering punctuation. Verify secure and unsupported fields in each OS. Use synthetic input.
5. Run in airplane mode. Check performance on at least one lower-powered device. Measure lift-to-insert latency, memory, top-choice accuracy, top-three coverage and corrections per 100 words. Track unknown words separately. Compare the same vocabulary conditions when claiming an improvement.

### Release gates

- No spontaneous edits to prior text by the keyboard. If the host edits content, isolate it with a plain editor.
- No candidate leakage between text fields. A stale suggestion must never replace new text.
- Hiding a word removes it from future suggestions and restoring it permits the word again. Literal typing stays intact.
- Before daily use, supply a larger licensed vocabulary, equivalent basic punctuation and numeric layouts, a safe way to revise the last choice, and user-controlled persistent preferences.
- Before store submission, choose unique IDs, review licenses and distribution rights, add release assets and privacy disclosures, run hardware accessibility and performance tests, and complete store-specific review. Keep signing credentials with the publisher.

## Funding proposal

Offer an optional **$4.99 one-time Supporter Pack** in the companion app's settings, with a cosmetic badge and practice-screen themes. Use a restorable non-consumable through StoreKit and a non-consumable one-time product through Google Play Billing. Keep billing libraries, purchase state, and promotion outside the keyboard. The engine and typing experience stay identical for everyone, including source builds. No payment code or product IDs exist in this prototype.

Another option is a sponsorship link on the public repository once a maintainer has set up sponsorships. No contribution is required to install or use the keyboard.

Policy references to revisit before release include [Apple App Review Guidelines 3.1.1 and 4.4](https://developer.apple.com/app-store/review/guidelines/), [Apple keyboard access](https://developer.apple.com/documentation/uikit/configuring-open-access-for-a-custom-keyboard), and [Google Play payments policy](https://support.google.com/googleplay/android-developer/answer/9858738?hl=en).
