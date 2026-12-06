#!/bin/sh
# ++C Runtime Library
# Licensed under the MIT License

CLOC=${CLOC:-cloc}
exclude_dirs='build,build-cov,out'
remaining=$#

while [ "$remaining" -gt 0 ]; do
    case $1 in
        --exclude-dir=*)
            dirs=${1#--exclude-dir=}
            if [ -n "$dirs" ]; then
                exclude_dirs=$exclude_dirs,$dirs
            fi
            shift
            ;;

        --exclude-dir)
            if [ "$remaining" -gt 1 ]; then
                shift
                dirs=$1
                if [ -n "$dirs" ]; then
                    exclude_dirs=$exclude_dirs,$dirs
                fi
                shift
                remaining=$((remaining - 1))
            else
                arg=$1
                shift
                set -- "$@" "$arg"
            fi
            ;;

        *)
            arg=$1
            shift
            set -- "$@" "$arg"
            ;;
    esac

    remaining=$((remaining - 1))
done

exec "$CLOC" "$@" \
    "--exclude-dir=$exclude_dirs" \
    "--force-lang=C,ppc" \
    "--force-lang=C/C++ Header,pph" \
    "--force-lang=make,uefi" \
    "--force-lang=make,mk" \
    "--force-lang=C,inl"