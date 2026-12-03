# Native streaming integration

Adapted from PSTubeMusic/native0.08 by this user. Original standalone workspace/builds left unchanged. Source headers preserve GPL-3.0-or-later notices. AvPlayer ABI declarations retain their shadPS4 GPL-2.0-or-later attribution. nlohmann/json3.11.3 retains its MIT license in json.hpp. No PartyHub native_graphics renderer is imported; HYPNOTIC supplies rendering.

YouTube request structure retains attribution to PupueStudios/ViTube-Music5f96513c279040d96f01f5f1634366643fde0050. SoundCloud request flow retains PSTubeMusic desktop/yt-dlp provenance. Native SoundCloud remains unverified/unresolved. Streaming code uses verifiedHTTPS and no PC relay; no provider account login is implemented.

Public CA trust bundle: Mozilla CA certificates distributed by curl CA Extract (https://curl.se/docs/caextract.html), MPL-2.0. See cacert.pem, CA_BUNDLE_SOURCE.json and MPL-2.0.txt. Certificate validation, hostname checks and validity checks remain enabled. No implementation code copied from reference projects.
