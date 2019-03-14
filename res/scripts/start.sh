#!/bin/bash
date=$(date +"%m-%d-%y-%T")

case "$1" in
    start)
        echo "Start RePanel"
                killall -9 repanel > /dev/null 2>&1
         cd /repanel/
                 ulimit -u unlimited
         ulimit -n 50720
         ulimit -s 50720
         ulimit -i 50720
         ulimit -l 264
                 ./repanel > /dev/null 2>&1 &
        echo "Start Done!"
        ;;
    stop)
        echo "Stopping RePanel"
                killall -9 repanel > /dev/null 2>&1
            echo "Stop Done!"
        ;;
                uptime)
        stat=$(pidof repanel)
                upt=$( ps -p $stat -o etime=)
        echo "RePanel Uptime":$upt
        ;;
    check)
        stat=$(pidof repanel)
                upt=$( ps -p $stat -o etime=)
                if [ -z "$stat" ] ; then
                echo "RePanel Not Running"
                /repanel/restream.sh start
                echo "Restaring RePanel [`date`]..." >> /repanel/log/restart.log
                else
        echo "RePanel OK - Uptime":$upt
                fi
        ;;
    restart)
        echo "Restarting RePanel"
        killall -9 repanel > /dev/null 2>&1
        sleep 0.5;
        cd /repanel/
    ulimit -u unlimited
    ulimit -n 50720
    ulimit -s 50720
    ulimit -i 50720
    ulimit -l 264
        ./repanel > /dev/null 2>&1 &
        echo "Restart Done!"
        ;;
    *)
        echo "usage:`basename $0` start | stop | restart | check | uptime"
        exit 1
        ;;
