# Security

## Status of the TLS and cryptography code

Mana implements a TLS 1.3 client and server, a TLS 1.2 client, X.509
path checks, and the hashes, ciphers, key exchanges, and signatures they
use, in Mana, in `std/tls` and `std/crypto`. The `crypto_*`, `tls*`,
and `x509_*` cases in `tests/accept` check the hashes, ciphers, X25519,
and P-256 against known-answer vectors from the specifications, RSA and
P-384 signatures against vectors from OpenSSL, and TLS 1.3 with
handshakes between Mana's own client and server. `tests/tls12.sh`
completes TLS 1.2 handshakes with `openssl s_server` for RSA and ECDSA
certificates when OpenSSL is installed.

This code has not had an external security audit. Do not rely on it to
protect data whose exposure would cause harm until an audit is
published. On macOS and Windows the operating system verifies server
certificate chains, through the Security framework and `crypt32`. On
Linux, Mana checks chains against the system certificate files.

The TLS 1.2 client requires the extended master secret extension
(RFC 7627) and refuses a server that does not offer it, which closes the
triple handshake attack. Key exchange uses X25519, P-256, or P-384; the
private scalar multiplication for P-256 and P-384 uses a fixed window with
constant-time table selection.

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
