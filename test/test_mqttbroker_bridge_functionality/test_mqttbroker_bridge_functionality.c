/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2023 SoftAtHome
**
** Redistribution and use in source and binary forms, with or without modification,
** are permitted provided that the following conditions are met:
**
** 1. Redistributions of source code must retain the above copyright notice,
** this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above copyright notice,
** this list of conditions and the following disclaimer in the documentation
** and/or other materials provided with the distribution.
**
** Subject to the terms and conditions of this license, each copyright holder
** and contributor hereby grants to those receiving rights under this license
** a perpetual, worldwide, non-exclusive, no-charge, royalty-free, irrevocable
** (except for failure to satisfy the conditions of this license) patent license
** to make, have made, use, offer to sell, sell, import, and otherwise transfer
** this software, where such license applies only to those patent claims, already
** acquired or hereafter acquired, licensable by such copyright holder or contributor
** that are necessarily infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright holders and
** non-copyrightable additions of contributors, in source or binary form) alone;
** or
**
** (b) combination of their Contribution(s) with the work of authorship to which
** such Contribution(s) was added by such copyright holder or contributor, if,
** at the time the Contribution is added, such addition causes such combination
** to be necessarily infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any copyright
** holder or contributor is granted under this license, whether expressly, by
** implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
** AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
** IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
** ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR CONTRIBUTORS BE
** LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
** DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
** SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
** CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
** OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE
** USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/
#include <stdlib.h>
#include <stdio.h>
#include <setjmp.h>
#include <stdarg.h>
#include <cmocka.h>

#include "mqttbroker.h"
#include "dm_mqttbroker.h"
#include "interface.h"
#include "mosquitto_proc.h"

#include "mock.h"
#include "test_mqttbroker_bridge_functionality.h"
#include "test_common.h"


static const char* odl_defs = "../../odl/tr181-mqttbroker_definition.odl";

static amxo_parser_t parser;
amxd_object_t* dev_obj = NULL;
static void* priv = NULL;


int test_mqttbroker_setup(UNUSED void** state) {
    amxd_dm_t* dm = mock_mqttbroker_init_dm();
    amxd_object_t* root_obj = NULL;

    assert_int_equal(amxo_parser_init(&parser), 0);

    root_obj = amxd_dm_get_root(dm);
    assert_non_null(root_obj);

    amxo_resolver_ftab_add(&parser, "mqtt_broker_start", AMXO_FUNC(_mqtt_broker_start));
    amxo_resolver_ftab_add(&parser, "mqtt_broker_toggled", AMXO_FUNC(_mqtt_broker_toggled));
    amxo_resolver_ftab_add(&parser, "mqtt_broker_updated", AMXO_FUNC(_mqtt_broker_updated));
    amxo_resolver_ftab_add(&parser, "mqtt_broker_added", AMXO_FUNC(_mqtt_broker_added));
    amxo_resolver_ftab_add(&parser, "mqtt_broker_removed", AMXO_FUNC(_mqtt_broker_removed));
    amxo_resolver_ftab_add(&parser, "mqtt_broker_cleanup", AMXO_FUNC(_mqtt_broker_cleanup));
    amxo_resolver_ftab_add(&parser, "mqtt_broker_auth_changed", AMXO_FUNC(_mqtt_broker_auth_changed));
    amxo_resolver_ftab_add(&parser, "mqtt_broker_acl_changed", AMXO_FUNC(_mqtt_broker_acl_changed));
    amxo_resolver_ftab_add(&parser, "mqtt_broker_user_changed", AMXO_FUNC(_mqtt_broker_user_changed));
    amxo_resolver_ftab_add(&parser, "addBroker", AMXO_FUNC(_addBroker));
    amxo_resolver_ftab_add(&parser, "deleteBroker", AMXO_FUNC(_deleteBroker));
    amxo_resolver_ftab_add(&parser, "getBroker", AMXO_FUNC(_getBroker));
    amxo_resolver_ftab_add(&parser, "setEnable", AMXO_FUNC(_setEnable));
    amxo_resolver_ftab_add(&parser, "mqtt_broker_bridge_changed", AMXO_FUNC(_mqtt_broker_bridge_changed));
    amxo_resolver_ftab_add(&parser, "mqtt_broker_bridge_sub_changed", AMXO_FUNC(_mqtt_broker_bridge_sub_changed));
    amxo_resolver_ftab_add(&parser, "mqtt_broker_bridge_server_changed", AMXO_FUNC(_mqtt_broker_bridge_server_changed));


    assert_int_equal(amxo_parser_parse_file(&parser, odl_defs, root_obj), 0);
    handle_events();

    dev_obj = amxd_object_findf(&dm->object, "MQTTBroker.");

    return 0;
}

int test_mqttbroker_teardown(UNUSED void** state) {
    amxd_dm_t* dm = mock_mqttbroker_get_dm();

    assert_int_equal(_mqttbroker_main(1, dm, &parser), 0);
    amxo_parser_clean(&parser);
    mock_mqttbroker_cleanup_dm();

    return 0;
}

void test_broker_dm_create(UNUSED void** state) {
    amxd_dm_t* dm = mock_mqttbroker_get_dm();
    amxd_trans_t trans;
    amxc_var_t params;
    amxd_object_t* dummy_broker = NULL;


    amxd_trans_init(&trans);
    amxc_var_init(&params);

    amxd_trans_select_pathf(&trans, "MQTTBroker.Broker");
    amxd_trans_add_inst(&trans, 0, "testBroker");
    amxd_trans_set_value(uint32_t, &trans, "Port", 1885);
    amxd_trans_set_value(uint32_t, &trans, "BrokerID", 99);
    amxd_trans_set_value(bool, &trans, "Enable", false);
    assert_int_equal(amxd_trans_apply(&trans, dm), 0);

    handle_events();
    dummy_broker = amxd_dm_findf(mock_mqttbroker_get_dm(), "MQTTBroker.Broker.testBroker");
    assert_non_null(dummy_broker);
    assert_int_equal(amxd_object_get_params(dummy_broker, &params, amxd_dm_access_protected), 0);
    amxc_var_dump(&params, STDOUT_FILENO);
    assert_string_equal(GET_CHAR(&params, "Status"), "Disabled");

    priv = dummy_broker->priv;

    amxd_trans_clean(&trans);
    amxc_var_clean(&params);
}

void test_broker_error_status(UNUSED void** state) {
    amxd_dm_t* dm = mock_mqttbroker_get_dm();
    amxd_trans_t trans;
    amxc_var_t params;
    amxd_object_t* dummy_broker = NULL;
    size_t len = 0;
    FILE* file = NULL;
    ssize_t read = 0;
    char* line = NULL;

    amxd_trans_init(&trans);
    amxc_var_init(&params);

    dummy_broker = amxd_dm_findf(mock_mqttbroker_get_dm(), "MQTTBroker.Broker.testBroker");
    amxd_trans_select_object(&trans, dummy_broker);
    amxd_trans_set_value(bool, &trans, "Enable", true);
    assert_int_equal(amxd_trans_apply(&trans, dm), 0);
    handle_events();
    assert_int_equal(amxd_object_get_params(dummy_broker, &params, amxd_dm_access_protected), 0);
    amxc_var_dump(&params, STDOUT_FILENO);
    assert_string_equal(GET_CHAR(&params, "Status"), "Error");
    file = fopen("/var/mqttbroker/broker_99_mosquitto.conf", "r");
    if(file == NULL) {
        perror("unable to open mosquitto\n");
        return;
    }
    while((read = getline(&line, &len, file)) != -1) {
        if(read > 0) {
            printf("line: %s\n", line);
        }
    }

    amxd_trans_clean(&trans);
    amxc_var_clean(&params);
    free(line);
    fclose(file);
}

void test_broker_bridge_create(UNUSED void** state) {
    amxd_dm_t* dm = mock_mqttbroker_get_dm();
    amxd_trans_t trans;
    amxc_var_t params;
    amxd_object_t* dummy_bridge = NULL;


    amxd_trans_init(&trans);
    amxc_var_init(&params);

    /*****************Bridge************* */
    amxd_trans_select_pathf(&trans, "MQTTBroker.Broker.testBroker.Bridge.");
    amxd_trans_add_inst(&trans, 0, "cpe-Bridge-1");
    amxd_trans_set_value(bool, &trans, "Enable", false);
    amxd_trans_set_value(cstring_t, &trans, "Name", "test");
    assert_int_equal(amxd_trans_apply(&trans, dm), 0);

    handle_events();
    /***********object1*********** */
    dummy_bridge = amxd_dm_findf(dm, "MQTTBroker.Broker.testBroker.Bridge.cpe-Bridge-1.");
    assert_non_null(dummy_bridge);
    assert_int_equal(amxd_object_get_params(dummy_bridge, &params, amxd_dm_access_protected), 0);
    amxc_var_dump(&params, STDOUT_FILENO);
    assert_string_equal(GET_CHAR(&params, "Status"), "Disabled");


    amxd_trans_clean(&trans);
    amxc_var_clean(&params);
}

void test_mqtt_broker_bridge_enable(UNUSED void** state) {
    amxd_dm_t* dm = mock_mqttbroker_get_dm();
    amxd_trans_t trans;
    amxd_trans_t trans1;
    amxd_trans_t trans2;
    amxd_trans_t trans4;
    amxd_trans_t trans5;
    amxd_trans_t trans6;

    amxc_var_t params;
    amxd_object_t* dummy_broker = NULL;
    amxd_object_t* dummy_bridge = NULL;


    amxd_trans_init(&trans);
    amxd_trans_init(&trans1);
    amxd_trans_init(&trans2);
    amxd_trans_init(&trans4);
    amxd_trans_init(&trans5);
    amxd_trans_init(&trans6);

    amxc_var_init(&params);

    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);

    /*******************Broker************* */
    dummy_broker = amxd_dm_findf(dm, "MQTTBroker.Broker.testBroker");
    assert_non_null(dummy_broker);
    amxd_trans_select_object(&trans1, dummy_broker);
    amxd_trans_set_value(bool, &trans1, "Enable", true);
    amxd_trans_set_value(cstring_t, &trans1, "Interface", "lan");
    assert_int_equal(amxd_trans_apply(&trans1, dm), 0);

    /*****************Bridge************* */
    dummy_bridge = amxd_dm_findf(dm, "MQTTBroker.Broker.testBroker.Bridge.cpe-Bridge-1");
    assert_non_null(dummy_bridge);
    amxd_trans_select_object(&trans, dummy_bridge);
    amxd_trans_set_value(bool, &trans, "Enable", true);
    assert_int_equal(amxd_trans_apply(&trans, dm), 0);

/*************************Server************ */
    amxd_trans_select_pathf(&trans2, "MQTTBroker.Broker.testBroker.Bridge.cpe-Bridge-1.Server");
    amxd_trans_add_inst(&trans2, 0, "cpe-Server-1");
    amxd_trans_set_value(bool, &trans2, "Enable", true);
    amxd_trans_set_value(uint32_t, &trans2, "Port", 1885);
    amxd_trans_set_value(cstring_t, &trans2, "Address", "192.168.1.1");
    assert_int_equal(amxd_trans_apply(&trans2, dm), 0);
    /****second server **** */
    amxd_trans_select_pathf(&trans5, "MQTTBroker.Broker.testBroker.Bridge.cpe-Bridge-1.Server");
    amxd_trans_add_inst(&trans5, 0, "cpe-Server-2");
    amxd_trans_set_value(bool, &trans5, "Enable", false);
    amxd_trans_set_value(uint32_t, &trans5, "Port", 1886);
    amxd_trans_set_value(cstring_t, &trans5, "Address", "192.168.1.1");
    assert_int_equal(amxd_trans_apply(&trans5, dm), 0);
    /*********topic1*********** */
    amxd_trans_select_pathf(&trans4, "MQTTBroker.Broker.testBroker.Bridge.cpe-Bridge-1.Subscription");
    amxd_trans_add_inst(&trans4, 0, "cpe-Subscription-1");
    amxd_trans_set_value(bool, &trans4, "Enable", true);
    amxd_trans_set_value(cstring_t, &trans4, "Topic", "testTopic");
    amxd_trans_set_value(cstring_t, &trans4, "Direction", "both");
    assert_int_equal(amxd_trans_apply(&trans4, dm), 0);
    /****************topic 2 *****/
    amxd_trans_select_pathf(&trans6, "MQTTBroker.Broker.testBroker.Bridge.cpe-Bridge-1.Subscription");
    amxd_trans_add_inst(&trans6, 0, "cpe-Subscription-2");
    amxd_trans_set_value(bool, &trans6, "Enable", false);
    amxd_trans_set_value(cstring_t, &trans6, "Topic", "testTopic2");
    amxd_trans_set_value(cstring_t, &trans6, "Direction", "both");
    assert_int_equal(amxd_trans_apply(&trans6, dm), 0);

    /************ */
    handle_events();

    assert_non_null(dummy_broker);
    assert_int_equal(amxd_object_get_params(dummy_broker, &params, amxd_dm_access_protected), 0);
    amxc_var_dump(&params, STDOUT_FILENO);
    assert_string_equal(GET_CHAR(&params, "Status"), "Enabled");

    amxd_trans_clean(&trans1);
    amxd_trans_clean(&trans2);
    amxd_trans_clean(&trans4);
    amxd_trans_clean(&trans5);
    amxd_trans_clean(&trans6);
    amxd_trans_clean(&trans);
    amxc_var_clean(&params);

}

void test_config_file_content(UNUSED void** state) {

    amxc_string_t str;
    size_t len = 0;
    FILE* file;
    ssize_t read = 0;
    char* line = NULL;
    bool found_data_1 = false;
    bool found_data_2 = false;
    bool found_data_3 = false;
    bool found_data_4 = false;
    bool found_data_5 = false;
    bool found_data_6 = false;
    bool found_data_7 = false;
    bool found_data_8 = false;

    file = fopen("/var/mqttbroker/broker_99_mosquitto.conf", "r");
    if(file == NULL) {
        perror("Error opening file");
        assert_non_null(file);
    }

    amxc_string_init(&str, 0);

    while((read = getline(&line, &len, file)) != -1) {
        if(read > 0) {
            printf("Read line: %s\n", line);
            amxc_string_set(&str, line);

            if(amxc_string_search(&str, "testBroker", 0) != -1) {
                found_data_1 = true;
            }
            if(amxc_string_search(&str, "connection test", 0) != -1) {
                found_data_2 = true;
            }
            if(amxc_string_search(&str, "address 192.168.1.1:1885", 0) != -1) {
                found_data_3 = true;
            }
            if(amxc_string_search(&str, "topic testTopic both 0 ", 0) != -1) {
                found_data_4 = true;
            }
            if(amxc_string_search(&str, "bridge_protocol_version mqttv50", 0) != -1) {
                found_data_5 = true;

            }
            if(amxc_string_search(&str, "cleansession true", 0) != -1) {
                found_data_6 = true;

            }
            if(amxc_string_search(&str, "keepalive_interval 60", 0) != -1) {
                found_data_7 = true;
            }
            if(amxc_string_search(&str, "cleansession true", 0) != -1) {
                found_data_8 = true;
            }

            amxc_string_reset(&str);

        }
    }

    assert_true(found_data_1);
    assert_true(found_data_2);
    assert_true(found_data_3);
    assert_true(found_data_4);
    assert_true(found_data_5);
    assert_true(found_data_6);
    assert_true(found_data_7);
    assert_true(found_data_8);
    amxc_string_clean(&str);
    free(line);
    fclose(file);
}

void test_mqtt_broker_multiple_servers(UNUSED void** state) {
    amxd_dm_t* dm = mock_mqttbroker_get_dm();
    amxd_trans_t trans;
    amxd_trans_t trans2;
    amxc_var_t params;
    amxd_object_t* dummy_first_server = NULL;
    amxd_object_t* dummy_second_server = NULL;

    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);


    amxd_trans_init(&trans);
    amxd_trans_init(&trans2);
    amxc_var_init(&params);

    /*******************First server************* */
    dummy_first_server = amxd_dm_findf(dm, "MQTTBroker.Broker.testBroker.Bridge.cpe-Bridge-1.Server.cpe-Server-1");
    amxd_trans_select_object(&trans, dummy_first_server);
    amxd_trans_set_value(cstring_t, &trans, "Address", "192.168.1.1");
    amxd_trans_set_value(uint32_t, &trans, "Priority", 1);
    assert_int_equal(amxd_trans_apply(&trans, dm), 0);

    /****second server **** */
    dummy_second_server = amxd_dm_findf(dm, "MQTTBroker.Broker.testBroker.Bridge.cpe-Bridge-1.Server.cpe-Server-2");
    amxd_trans_select_object(&trans2, dummy_second_server);
    amxd_trans_set_value(bool, &trans2, "Enable", true);
    amxd_trans_set_value(uint32_t, &trans2, "Priority", 2);
    assert_int_equal(amxd_trans_apply(&trans2, dm), 0);

    handle_events();
    /***********First server*********** */
    assert_non_null(dummy_first_server);
    assert_int_equal(amxd_object_get_params(dummy_first_server, &params, amxd_dm_access_protected), 0);
    amxc_var_dump(&params, STDOUT_FILENO);
    /***********second server*********** */
    assert_non_null(dummy_second_server);
    assert_int_equal(amxd_object_get_params(dummy_second_server, &params, amxd_dm_access_protected), 0);
    amxc_var_dump(&params, STDOUT_FILENO);

    amxd_trans_clean(&trans);
    amxd_trans_clean(&trans2);
    amxc_var_clean(&params);
}

void test_mqtt_broker_multiple_topics(UNUSED void** state) {
    amxd_dm_t* dm = mock_mqttbroker_get_dm();
    amxd_trans_t first_trans, second_trans;
    amxc_var_t params;
    amxd_object_t* dummy_first_subscription = NULL;
    amxd_object_t* dummy_second_subscription = NULL;

    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);


    amxd_trans_init(&first_trans);
    amxd_trans_init(&second_trans);
    amxc_var_init(&params);


    /*******************First topic************* */
    dummy_first_subscription = amxd_dm_findf(dm, "MQTTBroker.Broker.testBroker.Bridge.cpe-Bridge-1.Subscription.cpe-Subscription-1");
    /*******************second topic************* */
    dummy_second_subscription = amxd_dm_findf(dm, "MQTTBroker.Broker.testBroker.Bridge.cpe-Bridge-1.Subscription.cpe-Subscription-2");
    amxd_trans_select_object(&second_trans, dummy_second_subscription);
    amxd_trans_set_value(bool, &second_trans, "Enable", true);
    assert_int_equal(amxd_trans_apply(&second_trans, dm), 0);

    handle_events();

    assert_non_null(dummy_first_subscription);
    assert_int_equal(amxd_object_get_params(dummy_first_subscription, &params, amxd_dm_access_protected), 0);
    amxc_var_dump(&params, STDOUT_FILENO);

    /*****Check the status of the second subscription is enabled *********/
    assert_non_null(dummy_second_subscription);
    assert_int_equal(amxd_object_get_params(dummy_second_subscription, &params, amxd_dm_access_protected), 0);
    amxc_var_dump(&params, STDOUT_FILENO);
    assert_string_equal(GET_CHAR(&params, "Status"), "Enabled");


    amxd_trans_clean(&first_trans);
    amxd_trans_clean(&second_trans);
    amxc_var_clean(&params);

}

void test_config_file_content_overwrite(UNUSED void** state) {
    size_t len = 0;
    FILE* file;
    ssize_t read = 0;
    char* line = NULL;
    amxc_string_t str;
    bool found_servers = false;
    bool found_topic = false;


    file = fopen("/var/mqttbroker/broker_99_mosquitto.conf", "r");
    if(file == NULL) {
        perror("Error opening file");
        assert_non_null(file);
    }

    amxc_string_init(&str, 0);

    while((read = getline(&line, &len, file)) != -1) {
        if(read > 0) {
            printf("line: %s\n", line);
            amxc_string_set(&str, line);

            if(amxc_string_search(&str, "addresses 192.168.1.1:1885, 192.168.1.1:1886", 0) != -1) {
                printf("Found 'servers adresses' in the file\n");
                found_servers = true;
            }
            if(amxc_string_search(&str, "topic testTopic2 both 0 ", 0) != -1) {
                printf("Found 'topic testTopic2' in the file\n");
                found_topic = true;
            }
            amxc_string_reset(&str);
        }
    }

    assert_true(found_servers);
    assert_true(found_topic);
    amxc_string_clean(&str);
    free(line);
    fclose(file);
}

void test_can_start_plugin(UNUSED void** state) {
    assert_int_equal(_mqttbroker_main(0, mock_mqttbroker_get_dm(), &parser), 0);
}

void test_enable_two_brokers(UNUSED void** state) {

    amxd_dm_t* dm = mock_mqttbroker_get_dm();
    amxd_trans_t trans;
    amxd_trans_t trans2;
    amxc_var_t params;
    amxd_object_t* dummy_broker = NULL;
    amxd_object_t* dummy_second_broker = NULL;

    amxd_trans_init(&trans);
    amxd_trans_init(&trans2);
    amxc_var_init(&params);

    /****first broker  */
    amxd_trans_select_pathf(&trans, "MQTTBroker.Broker");
    amxd_trans_add_inst(&trans, 0, "cpe-Broker-3");
    amxd_trans_set_value(uint32_t, &trans, "Port", 1886);
    amxd_trans_set_value(uint32_t, &trans, "BrokerID", 98);
    amxd_trans_set_value(cstring_t, &trans, "Interface", "lan");
    amxd_trans_set_value(bool, &trans, "Enable", true);
    assert_int_equal(amxd_trans_apply(&trans, dm), 0);

    /****create second broker with same port and BrokerID*** */
    amxd_trans_select_pathf(&trans2, "MQTTBroker.Broker");
    amxd_trans_add_inst(&trans2, 0, "cpe-Broker-4");
    amxd_trans_set_value(uint32_t, &trans2, "Port", 1886);
    amxd_trans_set_value(uint32_t, &trans2, "BrokerID", 98);
    amxd_trans_set_value(bool, &trans2, "Enable", true);
    assert_int_equal(amxd_trans_apply(&trans2, dm), 0);

    handle_events();
    /****first broker  */
    dummy_broker = amxd_dm_findf(dm, "MQTTBroker.Broker.cpe-Broker-3.");
    assert_non_null(dummy_broker);
    assert_int_equal(amxd_object_get_params(dummy_broker, &params, amxd_dm_access_protected), 0);
    amxc_var_dump(&params, STDOUT_FILENO);
    assert_string_equal(GET_CHAR(&params, "Status"), "Disabled");


    /****second broker */
    dummy_second_broker = amxd_dm_findf(dm, "MQTTBroker.Broker.cpe-Broker-4.");
    assert_non_null(dummy_second_broker);
    assert_int_equal(amxd_object_get_params(dummy_second_broker, &params, amxd_dm_access_protected), 0);
    amxc_var_dump(&params, STDOUT_FILENO);

    amxd_trans_clean(&trans);
    amxd_trans_clean(&trans2);
    amxc_var_clean(&params);

}

void test_enable_two_bridges(UNUSED void** state) {
    amxd_dm_t* dm = mock_mqttbroker_get_dm();
    amxd_trans_t trans;
    amxd_trans_t trans2;
    amxd_trans_t trans4;
    amxc_var_t params;
    amxd_object_t* dummy_second_bridge = NULL;
    amxc_string_t str;
    size_t len = 0;
    FILE* file;
    ssize_t read = 0;
    char* line = NULL;
    bool found_data_1 = false;
    bool found_data_2 = false;
    bool found_data_3 = false;
    bool found_data_4 = false;
    bool found_data_5 = false;
    bool found_data_6 = false;
    bool found_data_7 = false;
    bool found_data_8 = false;
    bool found_data_9 = false;



    amxd_trans_init(&trans);
    amxd_trans_init(&trans2);
    amxd_trans_init(&trans4);
    amxc_var_init(&params);

    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);



    /*****************Bridge 2************* */
    amxd_trans_select_pathf(&trans, "MQTTBroker.Broker.testBroker.Bridge.");
    amxd_trans_add_inst(&trans, 0, "cpe-Bridge-2");
    amxd_trans_set_value(bool, &trans, "Enable", true);
    amxd_trans_set_value(cstring_t, &trans, "Username", "sah");
    amxd_trans_set_value(cstring_t, &trans, "Password", "sah");
    amxd_trans_set_value(cstring_t, &trans, "Name", "testbridge");
    amxd_trans_set_value(cstring_t, &trans, "Alias", "cpe-Bridge-2");
    amxd_trans_set_value(cstring_t, &trans, "ClientID", "Bridge2");
    assert_int_equal(amxd_trans_apply(&trans, dm), 0);

    /*************************Server************ */
    amxd_trans_select_pathf(&trans2, "MQTTBroker.Broker.testBroker.Bridge.cpe-Bridge-2.Server");
    amxd_trans_add_inst(&trans2, 0, "cpe-Server-1");
    amxd_trans_set_value(bool, &trans2, "Enable", true);
    amxd_trans_set_value(uint32_t, &trans2, "Port", 1887);
    amxd_trans_set_value(cstring_t, &trans2, "Address", "192.168.1.1");
    assert_int_equal(amxd_trans_apply(&trans2, dm), 0);
    /*********topic1*********** */
    amxd_trans_select_pathf(&trans4, "MQTTBroker.Broker.testBroker.Bridge.cpe-Bridge-2.Subscription");
    amxd_trans_add_inst(&trans4, 0, "cpe-Subscription-1");
    amxd_trans_set_value(bool, &trans4, "Enable", true);
    amxd_trans_set_value(cstring_t, &trans4, "Topic", "test");
    amxd_trans_set_value(cstring_t, &trans4, "Direction", "both");
    assert_int_equal(amxd_trans_apply(&trans4, dm), 0);

    handle_events();
    /***********object1*********** */
    dummy_second_bridge = amxd_dm_findf(dm, "MQTTBroker.Broker.testBroker.Bridge.cpe-Bridge-2.");
    assert_non_null(dummy_second_bridge);
    assert_int_equal(amxd_object_get_params(dummy_second_bridge, &params, amxd_dm_access_protected), 0);
    amxc_var_dump(&params, STDOUT_FILENO);


    file = fopen("/var/mqttbroker/broker_99_mosquitto.conf", "r");
    if(file == NULL) {
        perror("Error opening file");
        assert_non_null(file);
    }

    amxc_string_init(&str, 0);

    while((read = getline(&line, &len, file)) != -1) {
        if(read > 0) {
            printf("Read line: %s\n", line);
            amxc_string_set(&str, line);

            if(amxc_string_search(&str, "test", 0) != -1) {
                found_data_1 = true;
            }
            if(amxc_string_search(&str, "connection test", 0) != -1) {
                found_data_2 = true;
            }
            if(amxc_string_search(&str, "address 192.168.1.1:1887", 0) != -1) {
                found_data_3 = true;
            }
            if(amxc_string_search(&str, "topic test both 0 ", 0) != -1) {
                found_data_4 = true;
            }
            if(amxc_string_search(&str, "bridge_protocol_version mqttv50", 0) != -1) {
                found_data_5 = true;

            }
            if(amxc_string_search(&str, "remote_username sah", 0) != -1) {
                found_data_6 = true;

            }
            if(amxc_string_search(&str, "remote_password sah", 0) != -1) {
                found_data_7 = true;
            }
            if(amxc_string_search(&str, "remote_clientid Bridge2", 0) != -1) {
                found_data_8 = true;
            }
            if(amxc_string_search(&str, "cleansession true", 0) != -1) {
                found_data_9 = true;

                amxc_string_reset(&str);
            }
            amxc_string_reset(&str);
        }
    }


    amxd_trans_clean(&trans);
    amxd_trans_clean(&trans2);
    amxd_trans_clean(&trans4);
    amxc_var_clean(&params);
    assert_true(found_data_1);
    assert_true(found_data_2);
    assert_true(found_data_3);
    assert_true(found_data_4);
    assert_true(found_data_5);
    assert_true(found_data_6);
    assert_true(found_data_7);
    assert_true(found_data_8);
    assert_true(found_data_9);
    amxc_string_clean(&str);
    free(line);
    fclose(file);

}

void test_parse_bridge_status(UNUSED void** state) {

    amxd_dm_t* dm = mock_mqttbroker_get_dm();
    amxd_trans_t trans;
    amxc_var_t params;
    amxd_object_t* dummy_broker = NULL;
    amxd_object_t* dummy_bridge = NULL;
    amxd_trans_init(&trans);
    amxc_var_init(&params);

    will_return(__wrap_amxm_execute_function, 0);
    will_return(__wrap_amxm_execute_function, 0);

    const char* log_connecting = "Bridge dummy_bridge sending CONNECT";
    const char* log_connected = "Received SUBACK from dummy_bridge ";

    dummy_broker = amxd_dm_findf(dm, "MQTTBroker.Broker.testBroker");
    /*****************bridge ********/
    amxd_trans_select_pathf(&trans, "MQTTBroker.Broker.testBroker.Bridge.");
    amxd_trans_add_inst(&trans, 0, "cpe-Bridge-3");
    amxd_trans_set_value(bool, &trans, "Enable", true);
    amxd_trans_set_value(cstring_t, &trans, "Name", "dummy_bridge");
    amxd_trans_set_value(cstring_t, &trans, "ClientID", "dummy_Bridge");
    assert_int_equal(amxd_trans_apply(&trans, dm), 0);

    handle_events();

    assert_non_null(dummy_broker);
    assert_int_equal(amxd_object_get_params(dummy_broker, &params, amxd_dm_access_protected), 0);
    amxc_var_dump(&params, STDOUT_FILENO);

    // Test "Connected" status update
    broker_parse_logs(log_connected);
    dummy_bridge = amxd_dm_findf(dm, "MQTTBroker.Broker.testBroker.Bridge.cpe-Bridge-3");
    assert_non_null(dummy_bridge);
    assert_int_equal(amxd_object_get_params(dummy_bridge, &params, amxd_dm_access_protected), 0);
    assert_string_equal(GET_CHAR(&params, "Status"), "Connected");
    amxc_var_dump(&params, STDOUT_FILENO);


    // Test "Connecting" status update
    broker_parse_logs(log_connecting);
    dummy_bridge = amxd_dm_findf(dm, "MQTTBroker.Broker.testBroker.Bridge.cpe-Bridge-3");
    assert_non_null(dummy_bridge);
    assert_int_equal(amxd_object_get_params(dummy_bridge, &params, amxd_dm_access_protected), 0);
    assert_string_equal(GET_CHAR(&params, "Status"), "Connecting");
    amxc_var_dump(&params, STDOUT_FILENO);


    amxd_trans_clean(&trans);
    amxc_var_clean(&params);
}

void test_parse_error_bridge_status(UNUSED void** state) {

    amxd_dm_t* dm = mock_mqttbroker_get_dm();
    amxd_trans_t trans;
    amxc_var_t params;
    amxd_object_t* dummy_broker = NULL;
    amxd_object_t* dummy_bridge = NULL;
    amxd_trans_init(&trans);
    amxc_var_init(&params);
    const char* log_error_unreachable = "Error creating bridge: Broken pipe. dummy_Bridge";

    dummy_broker = amxd_dm_findf(dm, "MQTTBroker.Broker.testBroker");
    dummy_bridge = amxd_dm_findf(dm, "MQTTBroker.Broker.testBroker.Bridge.cpe-Bridge-3");

    handle_events();

    assert_non_null(dummy_broker);
    assert_int_equal(amxd_object_get_params(dummy_broker, &params, amxd_dm_access_protected), 0);
    amxc_var_dump(&params, STDOUT_FILENO);

    assert_non_null(dummy_bridge);
    assert_int_equal(amxd_object_get_params(dummy_bridge, &params, amxd_dm_access_protected), 0);
    amxc_var_dump(&params, STDOUT_FILENO);
    assert_string_equal(GET_CHAR(&params, "Status"), "Connecting");

    // Test "Error_BrokerUnreachable" status update
    broker_parse_logs(log_error_unreachable);
    dummy_bridge = amxd_dm_findf(dm, "MQTTBroker.Broker.testBroker.Bridge.cpe-Bridge-3");
    assert_non_null(dummy_bridge);
    assert_int_equal(amxd_object_get_params(dummy_bridge, &params, amxd_dm_access_protected), 0);
    assert_string_equal(GET_CHAR(&params, "Status"), "Error_BrokerUnreachable");
    amxc_var_dump(&params, STDOUT_FILENO);

    amxd_trans_clean(&trans);
    amxc_var_clean(&params);

}
