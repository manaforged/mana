#!/bin/sh
case "$2" in
*/mana.mana)
    printf '#!/bin/sh\nexit 1\n' > "$4"
    chmod +x "$4"
    ;;
*)
    exec "$MANA_ENGINE_COMPILER" "$@"
    ;;
esac
