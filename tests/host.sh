mana_os=$(uname -s | tr '[:upper:]' '[:lower:]')
mana_arch=$(uname -m)
case "$mana_arch" in
    aarch64 | arm64) mana_arch=arm64 ;;
    amd64 | x86_64) mana_arch=x86_64 ;;
esac
mana_host="$mana_os-$mana_arch"
mana_snapshot="bootstrap/mana-$mana_host.s"

mana_require_snapshot() {
    if [ ! -f "$mana_root/$mana_snapshot" ]; then
        echo "no bootstrap snapshot for $mana_host: expected $mana_snapshot" >&2
        exit 1
    fi
}
