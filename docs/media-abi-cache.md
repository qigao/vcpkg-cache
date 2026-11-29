# Media-specific ABI producer

Tracks #319 and qigao/turbomedia#280. The foundation release stays separate.
The workflow uses TurboMedia's exact manifest and product overlays directly
from an immutable product commit, currently `96124c50bbdd197c694b11e6b3d0d9e91b5b0c4e`, with the
published v0.1.9 infrastructure. No recipes are copied into the default
foundation manifest. PR CI qualifies all seven native target/host profiles;
manual dispatch can select one profile for investigation.

Producer CI #2 completed Linux x64: 10 existing ABI hits and 13 missing
packages built, 23 staged ABI archives. The new matrix must qualify the
other six profiles as well. Each job stages canonical ABI ZIPs and the
preinstalled target/host closure. The assembly job verifies every ZIP,
installed archive, recipe Git object identity and shared infrastructure
contract; it publishes only a seven-profile installed-closure supplement,
per-profile ABI digest indexes and the manifest. Individual ABI ZIPs
remain in the producing workflow artifacts. No new release is created
by pull-request CI.

Once all seven profiles pass and the PR is merged, explicitly dispatch
the workflow on master with `platform=all`, the exact product recipe commit
and `publish_release=true` to publish `turbomedia-media-v0.1.9-1`.
That supplement is not the ordinary foundation release or a new Salts SDK
version. Do not replace its tag/assets; new recipe bytes require a new
supplement identity. Normal TurboMedia builds restore the checksum-qualified
installed closure, never compile third-party ports. Source builds belong
only to this producer. Native product CI remains a separate required gate.

CI #3 qualified six profiles, but Windows ARM64 failed in FFmpeg configure
because the recipe omitted the explicit MinGW target OS for aarch64 and
therefore selected MSYS. The corrected pin is `96124c50bbdd197c694b11e6b3d0d9e91b5b0c4e`. Requalify all
seven profiles; reuse only exact ABI cache entries from previously completed
producer runs. Completed ABI ZIPs and verified download inputs may be saved
even after a later port fails to reduce source-build repetition. vcpkg's
actual requested ABI remains authoritative; a changed port gets a new ABI.

CI #4 passed FFmpeg on Windows ARM64, then libvpx failed because its
MinGW recipe chose x86_64-win64-gcc for every non-x86 architecture. The
new pin `51a433acee8e9d7f601af666eaa04c85dbc7c16c` explicitly selects upstream arm64-win64-gcc and the
LLVM-MinGW compiler, with NASM omitted for ARM64. Cache restore remains
exact-ABI based. All seven profiles must qualify at the new recipe.

CI #6 passed the seven media profiles and assembly after preserving v0.1.9
release ancestry. The separate Lemon producer exposed a five-host matrix vs
six-host packer mismatch inherited from that release history. Align the
Lemon producer contract with its supported five hosts under a new immutable
1.0.1 package version; the media producer remains pinned to published
v0.1.9 infrastructure and the existing host tool versions.
