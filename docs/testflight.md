# Test SwipeLab on an iPhone without a Mac

GitHub hosts the Mac, Xcode builds the release archive, and Apple handles distribution through TestFlight. Use an active Apple Developer Program membership. A device UDID and local Xcode installation are unnecessary for this route. The unsigned IPA from the normal build cannot be installed directly.

**Keep Apple credentials out of the repository, issues, screenshots, chat and build logs.** Only the manual signing step uses the private key. Ordinary builds need no Apple credentials.

## Build 3 checkpoint

For existing internal testers, start here and then jump to step 4. Pushes to `build/3-testflight` and `main` run [Check native builds](../.github/workflows/build.yml). The iOS job uses the same [pinned XcodeGen download](../ios/ci/install-xcodegen.sh) as the release job. It verifies 0.1.0 (3) in the app and keyboard, embedded notices, bundle IDs, the extension type and Full Access off. The unsigned IPA checksum appears in the packaging log. The simulator checks host launch only.

For a candidate, retain the tested commit SHA, native workflow run URL and IPA checksum together. Review the diff against main and check the engine, Android and iOS jobs. Merging and distributing are separate owner decisions. The signed job can run only on main, so a candidate on a development branch requires a reviewed merge before step 4. Run the checks on the resulting main SHA. A different merge SHA needs its own record.

## 1. Register the two identifiers once

Open [Apple Developer › Identifiers](https://developer.apple.com/account/resources/identifiers/list). For each row choose **+**, **App IDs**, **App**, then **Explicit**. Use the same Apple team for both. Leave optional capabilities off.

| Description | Bundle ID |
| --- | --- |
| SwipeLab | `io.github.lb26-creator.swipelab` |
| SwipeLab Keyboard | `io.github.lb26-creator.swipelab.keyboard` |

In [App Store Connect › Apps](https://appstoreconnect.apple.com/apps), choose **+ › New App**. Create **one** iOS record for the first ID. Choose English (US), a name available to your team and a unique SKU such as `swipelab-ios-001`. The keyboard ships inside the app. If a bundle ID is unavailable, change the prefix in `ios/project.yml` and the verification in `ios/ci/archive.sh` together before making the app record. Accept any outstanding Apple agreements.

## 2. Protect the signing environment before adding a key

In [SwipeLab › Settings › Environments](https://github.com/lb26-creator/SwipeLab/settings/environments), create **testflight**. Under **Deployment branches and tags**, choose **Selected branches and tags** and allow only the **branch** `main`. Add a required reviewer you trust. As a solo maintainer you can add yourself and leave **Prevent self-review** off. Review the actual commit, workflow and scripts before approving each deployment.

A team API key can act across all apps on its team within its assigned role. Decide whether that scope is acceptable before storing one. Keep the key in the protected environment, never in an unprotected repository secret or a workflow input. Limit who can modify main and who can change these settings.

## 3. Supply Apple authorization

In [App Store Connect › Users and Access](https://appstoreconnect.apple.com/access/users), open **Integrations › App Store Connect API › Team Keys**. If access is pending, the Account Holder needs to request API access first. Use a dedicated team key authorized for provisioning, cloud-managed distribution signing and uploads. Individual keys cannot provision. Use the least privilege your team supports. Do not broaden an existing key just to troubleshoot an error.

Download the private key once and keep it in secure storage. In the **testflight** environment from step 2, add each value under **Environment secrets**.

| Secret name | Where to find it |
| --- | --- |
| `APPLE_TEAM_ID` | Ten-character Team ID in [Apple Developer membership details](https://developer.apple.com/account/#/membership) |
| `ASC_ISSUER_ID` | Issuer ID (UUID) on Apple's Team Keys page |
| `ASC_KEY_ID` | Ten-character ID next to the dedicated key |
| `ASC_PRIVATE_KEY` | Entire multiline contents of the downloaded .p8 file, including the first and last lines. Use plain text without extra quotes or Base64 conversion. |

Do not grant access to someone asking for the key in chat. If exposed, revoke it in App Store Connect and replace the environment secret with a fresh key.

## 4. Upload the internal build

1. Check that **0.1.0 (3)** is still unused in App Store Connect. Copy the full lowercase 40-character commit SHA from the successful native run on **main**. If main has changed, review and check the new SHA first.
2. When the owner authorizes internal distribution, open [Actions › Internal TestFlight](https://github.com/lb26-creator/SwipeLab/actions/workflows/testflight.yml). Choose **Run workflow**, select **main**, and paste that exact SHA into **source_sha**. A mismatch stops the run before signing. The workflow repeats all native checks at this commit without Apple secrets.
3. Compare the run's SHA to the reviewed commit before approving **Review deployments › testflight**. The protected job builds a fresh archive from that same commit, validates the app and keyboard, then requests cloud signing and internal upload. It never imports a candidate artifact. Xcode may create or update provisioning profiles. This export excludes the App Store and external testing.
4. Wait for Apple to process the build in **App Store Connect › Apps › SwipeLab › TestFlight**. Check the version, build and internal group. Address any processing or compliance notices. The native checks alone cannot verify installation.

The workflow run number no longer determines Apple's build number. If the upload outcome is uncertain, check App Store Connect before retrying. A rerun uses the same number. For a later build, update the project versions in [project.yml](../ios/project.yml) and their independent checks in [archive.sh](../ios/ci/archive.sh) together. Rebuild and review that revision before signing.

## 5. Install and try it

In TestFlight's **Internal Testing**, create an internal group, add your own App Store Connect user, then add the processed build. Install [Apple TestFlight](https://apps.apple.com/us/app/testflight/id899247664) on your iPhone and accept the invitation with your tester account.

Open SwipeLab once. In **Settings › General › Keyboard › Keyboards › Add New Keyboard**, choose **SwipeLab**. Leave Full Access off. Return to the practice field and hold the globe key to switch keyboards. Start with the sample phrase in Instant mode. Check that earlier words stay put after the next swipe and punctuation. Try Pick mode and hold a candidate to hide it for the session.

## If something fails

| Symptom | First check |
| --- | --- |
| Source check failed | Use the exact reviewed main commit, without a shortened SHA or extra spaces. |
| Run is waiting | Open the run and review the deployment request. |
| Missing key or invalid ID | Check the four environment secret names and that the private key retained its line breaks. |
| Signing error | Check the team, both explicit App IDs, provisioning and cloud distribution permissions. Do not revoke existing certificates to clear this error. |
| App record missing | Match the host bundle ID with the record under the same provider team. |
| No build on the phone | Check processing, the internal group, the selected build and the tester's Apple Account. |

References include [Apple team keys](https://developer.apple.com/documentation/appstoreconnectapi/creating-api-keys-for-app-store-connect-api), [cloud signing](https://developer.apple.com/videos/play/wwdc2021/10204/), [GitHub deployment environments](https://docs.github.com/en/actions/how-tos/deploy/configure-and-manage-deployments/manage-environments) and [internal testers](https://developer.apple.com/help/app-store-connect/test-a-beta-version/add-internal-testers).
