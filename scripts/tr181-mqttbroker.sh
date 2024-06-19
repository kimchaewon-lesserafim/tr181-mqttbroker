#!/bin/sh
[ -f /etc/environment ] && source /etc/environment
ulimit -c ${ULIMIT_CONFIGURATION:0}
name="tr181-mqttbroker"

case $1 in
    start|boot)
        source /etc/environment
        tr181-mqttbroker -D
        ;;
    stop|shutdown)
        if [ -f /var/run/${name}.pid ]; then
            kill `cat /var/run/${name}.pid`
        else
            killall ${name}
        fi
        ;;
    debuginfo)
        ubus-cli "MQTTBroker.?"
        ;;
    restart)
        $0 stop
        $0 start
        ;;
    fail)
        /etc/init.d/tr181-mqttbroker start
        ;;
    log)
        echo "TODO log tr181 mqttbroker"
        ;;
    *)
        echo "Usage : $0 [start|boot|stop|debuginfo|log]"
        ;;
esac
