#!/bin/sh
set -eu
mana_compiler=$1
mana_dir=$2
if ! command -v openssl > /dev/null 2>&1; then
    echo "skipped: TLS 1.2 handshakes need openssl"
    exit 0
fi
rm -rf "$mana_dir"
mkdir -p "$mana_dir"
cat > "$mana_dir/client.mana" << 'MANA'
import http;
import http.{ClientConfig, Request};
import process;

@effects(fs, network, process, clock, random)
fn main() {
    let args = process.args();
    let config = ClientConfig(roots = .Some(copy(args[1])));
    match http.send(Request(method = .Get, url = copy(args[2])), config) {
        .Ok(response) => print(response.status.code),
        .Err(error) => print(f"{error}"),
    }
}
MANA
"$mana_compiler" build "$mana_dir/client.mana" -o "$mana_dir/client" > /dev/null
mana_port=$((20000 + $$ % 20000))
for mana_kind in rsa ec p384; do
    mana_groups=""
    if [ "$mana_kind" = rsa ]; then
        mana_key="rsa:2048"
        mana_opts=""
    elif [ "$mana_kind" = ec ]; then
        mana_key="ec"
        mana_opts="-pkeyopt ec_paramgen_curve:prime256v1"
    else
        mana_key="ec"
        mana_opts="-pkeyopt ec_paramgen_curve:secp384r1"
        mana_groups="-groups secp384r1"
    fi
    openssl req -x509 -newkey "$mana_key" $mana_opts -nodes -days 2 \
        -keyout "$mana_dir/$mana_kind.key" -out "$mana_dir/$mana_kind.pem" \
        -subj "/CN=localhost" -addext "subjectAltName=DNS:localhost" > /dev/null 2>&1
    openssl s_server -accept "$mana_port" -cert "$mana_dir/$mana_kind.pem" \
        -key "$mana_dir/$mana_kind.key" -tls1_2 $mana_groups -www -quiet > /dev/null 2>&1 &
    mana_server=$!
    sleep 1
    mana_status=$("$mana_dir/client" "$mana_dir/$mana_kind.pem" "https://localhost:$mana_port/")
    kill "$mana_server" 2> /dev/null || true
    wait "$mana_server" 2> /dev/null || true
    if [ "$mana_status" != "200" ]; then
        echo "fail: TLS 1.2 handshake with a $mana_kind certificate: $mana_status"
        exit 1
    fi
    mana_port=$((mana_port + 1))
done
echo "pass: TLS 1.2 handshakes with RSA, P-256, and P-384 certificates"
