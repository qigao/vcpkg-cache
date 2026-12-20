# TurboMedia ABI qualification

`media-abi-cache.yml` checks out the workflow's own source tree. Dispatch it
on `master` for normal qualification. Pull requests exercise their candidate
tree. `product_ref` selects the separate TurboMedia recipe, whose manifest,
overlays, triplets and configuration remain product-owned.

The build uses the shared bootstrap, local files ABI cache and verified
source downloads. vcpkg computes package ABIs and builds cache misses.
Source, compiler and archive errors fail the build. Restored cache entries
can only satisfy the corresponding exact ABIs. The Windows ARM64 profile
requires the FFmpeg MinGW target OS and libvpx ARM64 compiler selection
provided by the product recipe.

Choose one profile for a targeted run or `all` to qualify all seven profiles.
Each job uploads its ABI ZIPs, digest index and installed archive. Assembly
checks every profile against the producing run, product recipe, shared cache
contract, triplets, sizes and digests. It writes `media-cache-manifest.json`
and `SHA256SUMS` to the combined workflow artifact. The recorded Git
identities are provenance only. The workflow has read-only repository
permissions and no Release publishing step.

Downstream builds use the shared `master` overlays and their own manifests.
Migrate consumers of old media archives before deleting the old Releases.
