#!/bin/sh /etc/rc.common

. /usr/lib/amx/scripts/amx_procd_init_functions.sh

START=START_ORDER
STOP=STOP_ORDER
USE_PROCD=1

name="tr181-mqttbroker"
PROG="/usr/bin/tr181-mqttbroker"
datamodel_root="MQTTBroker"
PROG_OPTIONS=""

start_service() {
    register_service ${name} ${PROG} ${PROG_OPTIONS}
}

stop_service() {
    deregister_service ${name}
}

fail() {
    /etc/init.d/tr181-mqttbroker stop
    /etc/init.d/tr181-mqttbroker start
}

extra_command fail "Failing ${name} service"