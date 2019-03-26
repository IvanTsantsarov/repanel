#!/bin/bash

dir=`dirname $0`

case "$1" in
    start)
        echo "Start backup please wait"
        cd /repanel
        zip Backup.zip *.ini
        echo "Update Done!"
        ;;
    restore)
        echo "Start restore backup please wait"
        cd /repanel
        unzip -o Backup.zip
        ./repanel.sh restart
        echo "Restore Done!"
        ;;
    *)
        echo "usage:`basename $0` start | restore"
        exit 1
        ;;
esac
