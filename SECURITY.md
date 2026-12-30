# Security policy

Integration of Xiaomi's camera app: permissions, SELinux rules, compatibility libraries and patches. The app itself is closed.

The [threat model](docs/security/threat-model.md) describes assets, entry points and trust boundaries. This file says how to judge a finding.

## Report a vulnerability

Use [private vulnerability reporting](https://github.com/PocoF3Releases/device_xiaomi_camera/security/advisories/new). Do not open a public issue or pull request for it.

Send the commit ID, the affected file and function, who can reach it, what happens, and how to reproduce it. A crash log or a small test program helps. Leave out serial numbers, accounts and personal data. This is a volunteer project without a bounty and without fixed response times.

Supported: the newest commit of the default branch and the newest public ROM built from it.

## Security invariants

Report any code that breaks one of these rules.

- The app is signed with the ROM's platform key and gets only the permissions in the files here. A new permission needs a camera function that uses it.
- Patches do not remove permission checks and do not add exported components.
- The compatibility libraries (`shims/`) check sizes and pointers that come from the app or the camera service.
- Patches do not add network access or new recipients for pictures and location.

## Reportable findings

- A way for another app to use the camera, storage or location rights of this app.
- Memory errors in `shims/`.
- SELinux rules that give platform apps more than the camera needs.

A finding needs a concrete path: the attacker, the entry point, the missing check and the effect. Name the assumption if something could not be verified.

## Severity context

| Severity | Effect |
| --- | --- |
| High | Another app takes pictures, records or reads the location without its own permission |
| Medium | Memory error that a crafted picture or video can trigger |
| Low | Crash of the camera app itself |

## Out of scope and accepted risks

- The camera runs in the domain of platform apps, because the vendor policy cannot name a private `system_ext` domain. Other apps with the ROM's platform key could use the same rules.
- Bugs inside Xiaomi's closed app and libraries, unless a patch here causes them.
- Anything that needs root first.
