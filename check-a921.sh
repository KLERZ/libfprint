#!/usr/bin/env bash
# Run the local build as the desktop user. Never run driver code under sudo.
set -euo pipefail
cd -- "$(dirname -- "$0")"
if (( EUID == 0 )); then
    echo "Run without sudo. Only setfacl may need permission." >&2
    exit 2
fi
if (( $# > 1 )) || [[ $# == 1 && $1 != --open && $1 != --verify && $1 != --compare && $1 != --cancel ]]; then
    echo "Usage: $0 [--open|--verify|--compare|--cancel]" >&2
    exit 2
fi
program="$PWD/_build/a921/examples/a921-check"
if [[ ! -x $program ]]; then
    echo "Build a921-check first." >&2
    exit 1
fi

if (( $# )); then
    nodes=()
    for dev in /sys/bus/usb/devices/*; do
        [[ -r $dev/idVendor && -r $dev/idProduct ]] || continue
        [[ $(<"$dev/idVendor") == 10a5 && $(<"$dev/idProduct") == a921 ]] || continue
        printf -v node '/dev/bus/usb/%03d/%03d' "$(<"$dev/busnum")" "$(<"$dev/devnum")"
        nodes+=("$node")
    done
    if (( ${#nodes[@]} != 1 )) || [[ ! -c ${nodes[0]} ]]; then
        echo "Expected a single accessible 10a5:a921 USB device node." >&2
        exit 1
    fi
    node=${nodes[0]}
    if [[ ! -r $node || ! -w $node ]]; then
        identity=$(stat -c '%d:%i:%t:%T' -- "$node")
        acl=$(getfacl -cpn -- "$node")
        restore_access() {
            # A device may have disappeared or been re-enumerated.
            if [[ -c $node && $(stat -c '%d:%i:%t:%T' -- "$node") == "$identity" ]]; then
                sudo /usr/bin/setfacl --set-file=- -- "$node" <<<"$acl" || {
                    echo "Could not restore the USB ACL on $node." >&2
                    exit 1
                }
            fi
        }
        echo "Requesting temporary read/write access to $node for this test."
        sudo /usr/bin/setfacl -m "u:$UID:rw" -- "$node"
        trap restore_access EXIT
        trap 'exit 130' INT
        trap 'exit 143' TERM
        trap 'exit 129' HUP
    fi
fi

runner=()
if [[ ${1:-} == --cancel ]]; then
    runner=(timeout --kill-after=3s 45s)
fi
LD_LIBRARY_PATH="${A921_TEST_LIBDIR:-$PWD/_build/a921/libfprint}" "${runner[@]}" "$program" "$@"
