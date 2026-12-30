# Threat model: camera package

## System

A closed app with the platform signature, plus open patches, rules and small libraries that connect it to Android 17.

## Assets

- Camera, microphone, pictures, videos and location
- The rights that come with the platform signature

## Entry points and attacker-controlled input

- Intents to the exported camera activities
- Pictures and videos that the app opens for editing
- Settings and results that the closed camera service returns

## Trust boundaries

1. Other apps to the camera app
2. App to `shims/` and the closed libraries
3. App to the camera service

## Assumptions that the code cannot show

The app and its libraries are in `vendor/xiaomi/camera` and cannot be reviewed as source.
