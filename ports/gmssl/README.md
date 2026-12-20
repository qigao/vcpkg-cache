# GmSSL vcpkg source assembly

## Read-only RSA private keys, port revision 48

`tls-rsa-read-only.patch` opens RSA keys for binary reading when a TLS
identity is loaded from a file. RSA key parsing requires no writes. A
read-only mount must still permit certificate and key matching. EC keys
retain text mode and stateful key types retain their update mode.
The TLS 1.2 and 1.3 external I/O contracts use a read-only copy of the
RSA key. Run CTest without write-override privileges or mount the fixture
directory read-only when running as root.

## Client version offers, port revision 47

`tls13-client-version-offers.patch` ignores unrecognized ClientHello version
values, including GREASE, per [RFC 8446 §4.2.1](https://www.rfc-editor.org/rfc/rfc8446#section-4.2.1).
The server still selects only configured versions, in server preference order.
The version-range contract covers mixed offers, TLS 1.2-only overlap,
no common version, malformed lengths and trailing bytes.

`tls12-client-buffered-handoff.patch` continues the TLS 1.2 client handshake
immediately after a range client consumes ServerHello. The dispatch contract
includes the first byte of the certificate record in that same read. Waiting
for another socket event before consuming it can stall a buffered transport.

## TLS 1.3 client ticket capacity

`tls13-post-handshake-framing.patch` discards a validated session ticket
when its serialized state exceeds local storage. The established connection
continues to receive application records. The capacity contract uses a
656-byte ticket, the size observed with OpenSSL-backed FreeSWITCH mutual TLS,
and checks that the cache callback receives no entry. [RFC 8446 §4.6.1](https://www.rfc-editor.org/rfc/rfc8446.html#section-4.6.1)

## RSA-PSS certificate verification, port revision 46

`x509-rsa-pss-sha256.patch` adds X.509 signature verification with
rsaEncryption issuer keys, SHA-256, MGF1-SHA256 and a 32-byte salt. The
AlgorithmIdentifier parser checks each parameter before selecting the existing
RSA-PSS verifier. TLS certificate policy recognizes the verified profile as
`rsa_pss_rsae_sha256`. See [RFC 4055 §3](https://www.rfc-editor.org/rfc/rfc4055.html#section-3)
and [RFC 8446 §4.2.3](https://www.rfc-editor.org/rfc/rfc8446.html#section-4.2.3).

## TLS 1.2 certificates signed by P-384 issuers using SHA-512

`x509-p384-sha512.patch` uses the existing P-384 verifier and the leftmost
384 bits of the SHA-512 digest. TLS 1.2 interprets `0x0603` as an ECDSA/SHA-512
hash/signature pair in the certificate allowlist. The protocol-aware check
uses the actual issuer for both presented intermediates and the selected
trust anchor. TLS 1.3 binds `0x0603` to P-521. [RFC 8446 §4.2.3](https://www.rfc-editor.org/rfc/rfc8446.html#section-4.2.3)

## Certificate validity diagnostics, port revision 45

`x509-validity-thread-safe-print.patch` removes the shared `ctime` storage from
`x509_validity_print`. The two dates use caller-owned stack text through POSIX
`ctime_r` or the Windows CRT `ctime_s`, retaining the local time zone, English
ctime layout, labels, indentation and trailing newline. Conversion failures
propagate through the existing error return; unsupported Windows CRT dates are
rejected before its invalid-parameter handler. No public interface, trust/time
validation policy, logging suppression, serialization or allocator change.

The reproducer is salts-core's existing concurrent TLS1.2/TLS1.3 M6 CTest:
[failed TSan job 129546092266](https://github.com/qigao/salts-core/actions/runs/42730173176/job/129546092266).
Focused format/concurrency regression belongs to the consumer's formal Crypto
test suite. Other upstream diagnostic `ctime` callers in OCSP, CRLs and TLS trace
are outside this bounded fix and are not claimed thread-safe.

API contracts: [POSIX ctime](https://pubs.opengroup.org/onlinepubs/9699919799/functions/ctime.html)
and [Windows ctime_s](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/ctime-s-ctime32-s-ctime64-s-wctime-s-wctime32-s-wctime64-s).

## Historical source ownership

The `gmssl 3.2.0#16` candidate keeps the GmSSL **package owner** and
source-adaptation pipeline in qigao/vcpkg-cache, but owns **no added
implementation `.c` or `.h` files**. The original upstream GmSSL source
is pinned at `guanzhi/GmSSL@7c9f02904ef33e59c87b4f16621cc8fd434e7579`.

The six optional/bounded native C extensions, six interface headers and
one private TLS 1.3 handshake-reader header are stored byte-for-byte in
[qigao/salts-core](https://github.com/qigao/salts-core)
(`crypto/gmssl-extensions/`), pinned by `portfile.cmake` to exact commit
`720abc55eca41cc7f676d0b5dbb38e8605d091b9`.
A **source-only** pinned fetch stages these files into the upstream checkout
*before building GmSSL*. The port never stores a second implementation
copy. `Salts::Crypto` links `GmSSL::GmSSL` from this installed static
archive and does not compile or archive a separate copy of GmSSL sources.

The 41 previously separate `.cmake` adaptation scripts have been
mechanically consolidated, in unchanged order, into four reviewed phases:
`overlays-01.cmake` through `overlays-04.cmake`. Each phase preserves the
original anchored transformations, source order and failure checks; no
functional crypto source or safety rule was deleted as part of consolidation.

`GmSSLConfig.cmake` and `portfile.cmake` remain package configuration,
the one original `.patch` remains a true upstream patch, and
`tests/` preserves 28 C11 contract test sources, fixtures and interop
scripts: these are **tests, not alternative implementations**.

This is a source/package ownership refactor **only**, versioned as
`gmssl 3.2.0#16` because the port source and ABI hash changed.

**Registry policy:** This repository now lists only the current
`3.2.0#16` port revision in `versions/g-/gmssl.json`, and the default
baseline also selects `#16`. All earlier GmSSL port-version entries were
intentionally removed. This does not rewrite Git history or revoke
previously published binary packages. Consumers explicitly resolving an
older port revision through this registry must update their own dependency
selection; this change does not silently migrate Crypto or production CNet.

Acceptance must include GmSSL native conformance on Linux/macOS/Windows,
Android ABI linkage, source ASan/UBSan/LSan and TSan, custom registry and
cache contracts, and end-to-end Crypto/OpenSSL TLS negative gates before
considering merge. There is no compatibility fallback or DSO.

The source-only extension relocation is a repository/path ownership update;
no upstream algorithm, ordered overlay, feature switch, or native compiler
profile is changed. Do not confuse the source-tree relocation with a
production Crypto/CNet API cutover; its exact dependent HEAD remains gated.
