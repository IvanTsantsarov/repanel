#!/bin/bash

echo "Update script not working! Please set remote_file"

: <<'END' # start block comment - remove this when site is changed - next two lines
dir=`dirname $0`
remote_file="<site address>"
local_file="/repanel/repanel"

case "$1" in
    start)
        echo "Start updating please wait"
        killall -9 repanel > /dev/null 2>&1
         wget -qN satarabia.com/repanel/repanel -O /repanel/repanel  > /dev/null 2>&1
         cd /repanel/
         ulimit -u unlimited
         ulimit -n 50720
         ulimit -s 50720
         ulimit -i 50720
         ulimit -l 264
         ./repanel > /dev/null 2>&1 &
        echo "Update done and RePanel up thank you!"
        ;;
    check)
        modified=$(curl --silent --head $remote_file | \
             awk '/^Last-Modified/{print $0}' | \
             sed 's/^Last-Modified: //')
        remote_size=$(curl -sI "$remote_file" | awk '/Content-Length/{gsub("\\r", ""); print $2}')
        if [ -z "$size" ]; then
        remote_size=$(curl -s "$remote_file" | wc -c)
        fi
        local_size=$(wc -c <"$local_file")
        if [ $local_size = $remote_size ]; then
        echo "RePanel OK - You have last update at": $modified
        else
        echo "RePanel Not Updated- Please update soon"
        /$dir/update.sh start
        fi
        ;;
    *)
        echo "usage:`basename $0` start | check"
        exit 1
        ;;
esac

END # end block comment
