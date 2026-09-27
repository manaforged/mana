# Security

## Status of the TLS and cryptography code

Mana implements TLS 1.2 and 1.3, X.509 path checks, and the hashes,
ciphers, key exchanges, and signatures they use, in Mana, in `std/tls`
and `std/crypto`. The `crypto_*`, `tls*`, and `x509_*` cases in
`tests/accept` check it against known-answer vectors from the
specifications and against handshakes with a local peer.

This code has not had an external security audit. Do not rely on it to
protect data whose exposure would cause harm until an audit is
published. On macOS and Windows the operating system verifies server
certificate chains, through the Security framework and `crypt32`. On
Linux, Mana checks chains against the system certificate files.

## Supported versions

Mana is pre-1.0. Security fixes land on `main` and ship in the next
release.

## Report a vulnerability

Report a vulnerability through GitHub private vulnerability reporting
on this repository: open the **Security** tab and select **Report a
vulnerability**. Do not open a public issue for a vulnerability.

Include the Mana version or commit, the platform, and a program or
steps that show the problem. A fix lands on `main` with a test case, and
the release notes name the problem after the fix ships.
