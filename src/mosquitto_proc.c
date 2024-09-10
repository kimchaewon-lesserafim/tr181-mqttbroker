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
#include <stdbool.h>
#include <string.h>
#include <pthread.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>
#include "mosquitto_proc.h"
#include "mqttbroker.h"
#include "dm_mqttbroker.h"
#include "firewall.h"
#include <netmodel/client.h>
#include <netmodel/common_api.h>

#define MOSQUITTO_CONF_PATH     MQTT_DIR
#define MOSQUITTO_CONF_FILE     "mosquitto.conf"
#define MOSQUITTO_PASSWORD_FILE "mosquitto.pass"
#define MOSQUITTO_ACL_FILE "mosquitto.acl"

#define PROCESS "process_mqttbroker"

#ifndef CONFIG_DEFAULT_CIPHER_SUITE_LIST
#define CONFIG_DEFAULT_CIPHER_SUITE_LIST ""
#endif

#define string_empty(X) ((X == NULL) || (*X == '\0'))
#define BUFFER_SIZE 1024

amxp_slot_fn_t termination_callback = NULL;

static inline char* broker_process_get_file_path(const char* alias, const char* file) {
    amxc_string_t path;
    char* ret = NULL;

    when_null(alias, exit);
    when_null(file, exit);

    amxc_string_init(&path, 0);
    amxc_string_setf(&path, "%s%s_%s", MOSQUITTO_CONF_PATH, alias, file);
    ret = amxc_string_take_buffer(&path);
    amxc_string_clean(&path);
exit:
    return ret;
}

static bool broker_process_create_empty_file(const char* path) {
    FILE* fPointer = fopen(path, "w");
    if(fPointer == NULL) {
        SAH_TRACEZ_ERROR(ME, "Failed to create MQTTBroker file: %s", path);
        return false;
    }
    fclose(fPointer);
    return true;
}

static bool broker_process_deleteConfig(char* path) {
    bool ret = true;
    if(access(path, F_OK) != 0) {
        // File does not exist
        return true;
    }

    if(unlink(path) == -1) {
        SAH_TRACEZ_NOTICE(ME, "Failed to unlink mosquitto file: %s", path);
        ret = false;
    }
    return ret;
}

static void broker_clean_files(amxd_object_t* object) {
    char* alias = amxd_object_get_value(cstring_t, object, "Alias", NULL);
    char* confFile = amxd_object_get_value(cstring_t, object, "ConfFile", NULL);
    char* passwdPath = broker_process_get_file_path(alias, MOSQUITTO_PASSWORD_FILE);
    char* aclPath = broker_process_get_file_path(alias, MOSQUITTO_ACL_FILE);

    broker_process_deleteConfig(passwdPath);
    broker_process_deleteConfig(aclPath);
    broker_process_deleteConfig(confFile);

    update_param_uint32(object, "PID", 0);
    update_param_string(object, "ConfFile", "");

    free(alias);
    free(passwdPath);
    free(aclPath);
    free(confFile);
}

static bool broker_process_create_passwd_file(amxd_object_t* object, const char* path) {
    bool res = false;
    struct stat buffer;
    amxc_string_t templ_str;
    cstring_t username = NULL;
    cstring_t password = NULL;
    amxp_subproc_t* process_passwd = NULL;
    amxd_object_t* users = NULL;

    when_null(object, exit);

    amxc_string_init(&templ_str, 0);
    amxc_string_setf(&templ_str, "%sUser", get_vendor_prefix());
    users = amxd_object_get_child(object, amxc_string_get(&templ_str, 0));
    amxc_string_clean(&templ_str);

    int exist = stat(path, &buffer);

    if(exist != 0) {
        broker_process_create_empty_file(path);
    }

    amxd_object_for_each(instance, it, users) {
        amxd_object_t* instance = amxc_container_of(it, amxd_object_t, it);
        username = amxd_object_get_value(cstring_t, instance, "Username", NULL);
        password = amxd_object_get_value(cstring_t, instance, "Password", NULL);
        bool ok_process = false;

        if((string_empty(username)) || (string_empty(password))) {
            free(username);
            free(password);
            continue;
        }

        if(amxp_subproc_new(&process_passwd) != 0) {
            SAH_TRACEZ_ERROR(ME, "Failed to create mosquitto_passwd process");
            goto err;
        }

        ok_process = amxp_subproc_start(process_passwd, (char*) "mosquitto_passwd", "-b", path, username, password, NULL); // add user and password to password file
        amxp_subproc_delete(&process_passwd);

        if(ok_process) {
            SAH_TRACEZ_ERROR(ME, "Failed to run mosquitto_passwd");
        }
err:
        free(username);
        free(password);
    }
    res = true;

exit:
    return res;
}

static bool broker_add_to_acl_file(amxd_object_t* userObj, const char* path, const char* user) {
    FILE* file = NULL;
    char line[BUFFER_SIZE] = {0};
    int user_found = 0;
    bool res = false;
    cstring_t topic = NULL;
    cstring_t access = NULL;
    amxd_object_t* acl = NULL;
    amxc_string_t user_prefix;

    when_null(userObj, exit);
    when_null(path, exit);
    when_null(user, exit);

    acl = amxd_object_get_child(userObj, "ACL");

    file = fopen(path, "a+");
    if(!file) {
        SAH_TRACEZ_ERROR(ME, "Error opening file");
        return res;
    }

    amxc_string_init(&user_prefix, 0);
    amxc_string_setf(&user_prefix, "user %s\n", user);

    while(fgets(line, sizeof(line), file)) {
        if(strcmp(line, amxc_string_get(&user_prefix, 0)) == 0) {
            user_found = 1;
            break;
        }
    }

    if(!user_found) {
        fprintf(file, "\nuser %s\n", user);
    }

    amxd_object_for_each(instance, it, acl) {
        amxd_object_t* instance = amxc_container_of(it, amxd_object_t, it);

        topic = amxd_object_get_value(cstring_t, instance, "Topic", NULL);
        access = amxd_object_get_value(cstring_t, instance, "AccessRights", NULL);

        if((string_empty(topic)) || (string_empty(access))) {
            free(topic);
            free(access);
            continue;
        }

        fprintf(file, "topic %s %s\n", access, topic);

        free(access);
        free(topic);
    }

    fclose(file);
    amxc_string_clean(&user_prefix);
    res = true;
exit:
    return res;
}

static bool broker_process_manage_acl(amxd_object_t* object, const char* path) {
    bool res = false;
    struct stat buffer;
    amxc_string_t templ_str;
    cstring_t username = NULL;
    amxd_object_t* users = NULL;
    int aclEntriesUser = 0;
    int aclEntriesTotal = 0;

    when_null(object, exit);

    amxc_string_init(&templ_str, 0);
    amxc_string_setf(&templ_str, "%sUser", get_vendor_prefix());
    users = amxd_object_get_child(object, amxc_string_get(&templ_str, 0));
    amxc_string_clean(&templ_str);

    int exist = stat(path, &buffer);

    if(exist != 0) {
        broker_process_create_empty_file(path);
    }

    amxd_object_for_each(instance, it, users) {
        amxd_object_t* instance = amxc_container_of(it, amxd_object_t, it);
        username = amxd_object_get_value(cstring_t, instance, "Username", NULL);

        if(string_empty(username)) {
            free(username);
            continue;
        }

        aclEntriesUser += amxd_object_get_value(uint32_t, instance, "ACLNumberOfEntries", NULL);
        if(aclEntriesUser > 0) {
            aclEntriesTotal += aclEntriesUser;
            broker_add_to_acl_file(instance, path, username);
        }

        free(username);
    }

    if(aclEntriesTotal > 0) {
        res = true;
    }

exit:
    return res;
}

static char* broker_process_query_user(const char* userPath) {
    amxb_bus_ctx_t* bus_ctx = amxb_be_who_has("Users");
    amxc_string_t templ_str;
    amxc_var_t res;
    const char* tmp = NULL;
    char* ret = NULL;

    amxc_string_init(&templ_str, 0);
    amxc_var_init(&res);

    if(string_empty(userPath)) {
        goto exit;
    }

    when_null_trace(bus_ctx, exit, ERROR, "No bus_ctx");

    amxc_string_setf(&templ_str, "%s.", userPath);
    amxc_string_replace(&templ_str, "..", ".", UINT32_MAX);
    amxc_string_replace(&templ_str, "Device.", "", UINT32_MAX);

    if(amxb_get(bus_ctx, amxc_string_get(&templ_str, 0), 0, &res, 10) != AMXB_STATUS_OK) {
        SAH_TRACEZ_ERROR(ME, "Failed to get user '%s' username", amxc_string_get(&templ_str, 0));
    }

    tmp = GETP_CHAR(&res, "0.0.Username");

    if(!tmp) {
        goto exit;
    }

    ret = strdup(tmp);
exit:
    amxc_string_clean(&templ_str);
    amxc_var_clean(&res);
    return ret;
}

static void slot_proc_stop(UNUSED const char* const sig_name,
                           UNUSED const amxc_var_t* const data,
                           UNUSED void* priv) {
    uint32_t brokerPid = 0;
    uint32_t pid = amxc_var_dyncast(uint32_t, amxc_var_get_key(data, "PID", AMXC_VAR_FLAG_DEFAULT));
    amxd_object_t* brokers = amxd_dm_findf(mqttbroker_get_dm(), "MQTTBroker.Broker.");

    amxd_object_for_each(instance, it, brokers) {
        amxd_object_t* instance = amxc_container_of(it, amxd_object_t, it);
        brokerPid = amxd_object_get_value(uint32_t, instance, "PID", NULL);
        if(brokerPid == pid) {
            SAH_TRACEZ_WARNING(ME, "AMX Signal recieved : %s => process id = %d (changing broker status to ERROR)", sig_name, pid);
            broker_clean_files(instance);
            update_param_string(instance, "Status", "Error");
            close_firewall(instance);
        }
    }
}

static bool check_if_conf_file_exists(amxd_object_t* object) {
    struct stat buffer;
    char* confFile = amxd_object_get_value(cstring_t, object, "ConfFile", NULL);
    int exist = stat(confFile, &buffer);
    free(confFile);
    if(exist == 0) {
        return true;
    } else {
        return false;
    }
}

static bool broker_process_unsetFW(amxd_object_t* object) {
    bool res = false;
    amxd_object_t* brokers = amxd_dm_findf(mqttbroker_get_dm(), "MQTTBroker.Broker.");

    when_null(object, exit);
    when_null(brokers, exit);

    amxd_object_for_each(instance, it, brokers) {
        amxd_object_t* instance = amxc_container_of(it, amxd_object_t, it);
        if((is_listener(object, instance))) {
            close_firewall(instance);
        }
    }
    res = true;
exit:
    return res;
}

static bool broker_process_setFW(amxd_object_t* object) {
    bool res = true;
    uint32_t enable = 0;
    cstring_t status = NULL;
    amxd_object_t* brokers = amxd_dm_findf(mqttbroker_get_dm(), "MQTTBroker.Broker.");

    when_null(object, exit);
    when_null(brokers, exit);

    status = amxd_object_get_value(cstring_t, object, "Status", NULL);
    if(strcmp(status, "Enabled") == 0) {
        res = true;
        goto exit;
    }

    amxd_object_for_each(instance, it, brokers) {
        amxd_object_t* instance = amxc_container_of(it, amxd_object_t, it);
        enable = amxd_object_get_value(uint32_t, instance, "Enable", NULL);
        if((enable) && (is_listener(object, instance))) {
            if(!open_firewall(instance)) {
                broker_process_unsetFW(object); //unset firewall of the other listeners of the failed broker
                res = false;
                goto exit;
            }
        }
    }

    res = true;

exit:
    free(status);
    return res;
}

static bool broker_process_writeConfig(amxd_object_t* object) {
    bool ret = false;
    amxd_object_t* mqttbroker = amxd_dm_findf(mqttbroker_get_dm(), "MQTTBroker.");
    amxd_object_t* brokers = amxd_dm_findf(mqttbroker_get_dm(), "MQTTBroker.Broker.");
    char* logDest = amxd_object_get_value(cstring_t, mqttbroker, "LogDest", NULL);
    char* logType = amxd_object_get_value(cstring_t, mqttbroker, "LogType", NULL);
    char* runAsUserPath = amxd_object_get_value(cstring_t, mqttbroker, "RunAsUser", NULL);
    bool connectionMessage = amxd_object_get_value(bool, mqttbroker, "ConnectionMessages", NULL);
    char* brokerAlias = amxd_object_get_value(cstring_t, object, "Alias", NULL);
    char* runAsUser = broker_process_query_user(runAsUserPath);
    uint32_t brokerID = get_BrokerID(object);
    char* confPath = NULL;
    amxc_string_t str;
    FILE* fPointer = NULL;

    amxc_string_init(&str, 0);
    amxc_string_setf(&str, "broker_%d", brokerID);
    confPath = broker_process_get_file_path(amxc_string_get(&str, 0), MOSQUITTO_CONF_FILE);
    amxc_string_clean(&str);

    fPointer = fopen(confPath, "w");

    if(fPointer == NULL) {
        // exit if not succeeded
        SAH_TRACEZ_ERROR(ME, "Failed to create MQTTBroker config file");
        goto exit;
    }

    fprintf(fPointer, "# Automatically generated configuration file\n");
    fprintf(fPointer, "# Do not change directly, use the MQTTBroker plug-in\n");
    fprintf(fPointer, "\n");
    fprintf(fPointer, "# General\n");

    if(!string_empty(runAsUser)) {
        fprintf(fPointer, "user %s\n", runAsUser);
    } else {
        fprintf(fPointer, "user root\n");
    }

    if(!string_empty(logDest)) {
        fprintf(fPointer, "log_dest %s\n", logDest);
    }
    if(!string_empty(logType)) {
        fprintf(fPointer, "log_type %s\n", logType);
    }

    fprintf(fPointer, "connection_messages %s\n", connectionMessage ? "true" : "false");

    fprintf(fPointer, "per_listener_settings true\n");
    fprintf(fPointer, "\n");

    amxd_object_for_each(instance, it, brokers) {
        amxd_object_t* instance = amxc_container_of(it, amxd_object_t, it);
        char* interface = amxd_object_get_value(cstring_t, instance, "Interface", NULL);
        amxc_var_t* netmodel_result = netmodel_getFirstParameter(interface, "NetDevName", NULL, NULL);
        char* newInterface = amxc_var_dyncast(cstring_t, netmodel_result);
        char* socketDomain = amxd_object_get_value(cstring_t, instance, "SocketDomain", NULL);
        uint32_t enable = amxd_object_get_value(uint32_t, instance, "Enable", NULL);
        char* alias = amxd_object_get_value(cstring_t, instance, "Alias", NULL);
        char* plugin = amxd_object_get_value(cstring_t, instance, "AuthPlugin", NULL);
        uint32_t port = amxd_object_get_value(uint32_t, instance, "Port", NULL);
        char* certFile = amxd_object_get_value(cstring_t, instance, "CertFile", NULL);
        char* keyFile = amxd_object_get_value(cstring_t, instance, "KeyFile", NULL);
        char* ciphers = amxd_object_get_value(cstring_t, instance, "Ciphers", NULL);
        bool engine = amxd_object_get_value(bool, instance, "TlsEngine", NULL);
        bool requireCert = amxd_object_get_value(bool, instance, "RequireCertificate", NULL);
        char* caFile = amxd_object_get_value(cstring_t, instance, "CAFile", NULL);
        char* caPath = amxd_object_get_value(cstring_t, instance, "CAPath", NULL);
        char* crlFile = amxd_object_get_value(cstring_t, instance, "CrlFile", NULL);
        bool idAsUsername = amxd_object_get_value(bool, instance, "UseIdentityAsUsername", NULL);
        char* passwdPath = broker_process_get_file_path(alias, MOSQUITTO_PASSWORD_FILE);
        char* aclPath = broker_process_get_file_path(alias, MOSQUITTO_ACL_FILE);
        uint32_t usersEntries = 0;
        amxc_string_t templ_str;

        amxc_string_init(&templ_str, 0);
        amxc_string_setf(&templ_str, "%sUserNumberOfEntries", get_vendor_prefix());
        usersEntries = amxd_object_get_value(uint32_t, instance, amxc_string_get(&templ_str, 0), NULL);
        amxc_string_clean(&templ_str);

        if((enable) && (is_listener(object, instance))) {
            update_param_string(object, "ConfFile", confPath);

            fprintf(fPointer, "# Listener '%s'\n", alias);
            fprintf(fPointer, "\n");
            fprintf(fPointer, "listener %d\n", port);
            fprintf(fPointer, "bind_interface %s\n", newInterface);

            if(!string_empty(socketDomain)) {
                if((strcmp(socketDomain, "ipv4") == 0) || (strcmp(socketDomain, "ipv6") == 0)) {
                    fprintf(fPointer, "socket_domain %s\n", socketDomain);
                }
            }

            if(usersEntries > 0) {
                fprintf(fPointer, "allow_anonymous false\n");
                fprintf(fPointer, "password_file %s\n", passwdPath);
                if(!broker_process_create_passwd_file(instance, passwdPath)) {
                    SAH_TRACEZ_WARNING(ME, "Failed to create password file");
                }
                if(broker_process_manage_acl(instance, aclPath)) {
                    fprintf(fPointer, "acl_file %s\n", aclPath);
                }
            } else {
                fprintf(fPointer, "allow_anonymous true\n");
            }

            if((!string_empty(certFile)) && (!string_empty(keyFile))) {
                fprintf(fPointer, "certfile %s\n", certFile);
                fprintf(fPointer, "keyfile %s\n", keyFile);
                if(!string_empty(ciphers)) {
                    // Check upon keyFile just to determine whether we want to use TLS or not.
                    fprintf(fPointer, "ciphers %s\n", ciphers);
                } else {
                    fprintf(fPointer, "ciphers %s\n", CONFIG_DEFAULT_CIPHER_SUITE_LIST);
                }
                if(engine) {
                    const char* tls_engine = getenv("DEFAULT_SSL_ENGINE_ID");
                    if(tls_engine && (tls_engine[0] != '\0')) {
                        fprintf(fPointer, "tls_engine %s\n", tls_engine);
                    } else {
                        fprintf(fPointer, "tls_engine ssle-client\n");
                    }
                    fprintf(fPointer, "tls_keyform engine\n");
                }
            }

            if(requireCert) {
                fprintf(fPointer, "require_certificate true\n");
                if(!string_empty(caFile)) {
                    fprintf(fPointer, "cafile %s\n", caFile);
                }
                if(!string_empty(caPath)) {
                    fprintf(fPointer, "capath %s\n", caPath);
                }
                if(!string_empty(crlFile)) {
                    fprintf(fPointer, "crlfile %s\n", crlFile);
                }
                if(idAsUsername) {
                    fprintf(fPointer, "use_identity_as_username true\n");
                }
            }

            if(!string_empty(plugin)) {
                fprintf(fPointer, "plugin %s\n", plugin);
            }

            fprintf(fPointer, "\n");
        }

        free(socketDomain);
        free(plugin);
        free(alias);
        free(interface);
        free(newInterface);
        free(certFile);
        free(keyFile);
        free(ciphers);
        free(caFile);
        free(caPath);
        free(crlFile);
        free(passwdPath);
        free(aclPath);
    }

    fclose(fPointer);
    ret = true;

exit:
    free(logDest);
    free(logType);
    free(confPath);
    free(brokerAlias);
    free(runAsUserPath);
    free(runAsUser);

    SAH_TRACEZ_NOTICE(ME, "MQTTBroker Config File Created");
    return ret;
}

/*
 * Returns:
 *  1 : path is directory
 *  0 : path does not exist
 * -1 : path exists but is no directory
 */
static int broker_process_isDir(const char* path) {
    struct stat statbuf;

    if(!stat(path, &statbuf)) {
        if(S_ISDIR(statbuf.st_mode)) {
            return 1;
        }

        SAH_TRACEZ_ERROR(ME, "Path '%s' exists but is no directory", path);
        return -1;
    }

    return 0;
}

static bool broker_process_checkDir(const char* path) {
    bool retval = false;
    char* mypath = NULL, * part = NULL, * p = NULL;

    if(!path) {
        SAH_TRACEZ_ERROR(ME, "Invalid argument");
        return false;
    }

    /* Shortcut check */
    switch(broker_process_isDir(path)) {
    case 1:
        return true;
        break;
    case -1:
        return false;
        break;
    default:
        break;
    }

    mypath = strdup(path);
    part = mypath;
    if(mypath[0] == '/') {
        part++;
    }

    while(true) {
        p = strchr(part, '/');
        if(p) {
            *p = 0;
        }

        switch(broker_process_isDir(mypath)) {
        case -1:
            goto error;
            break;
        case 0:
            if(mkdir(mypath, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH)) {
                SAH_TRACEZ_ERROR(ME, "Failed to create directory '%s': %m", mypath);
                goto error;
            }
            break;
        default:
            break;
        }

        if(!p) {
            break;
        }
        *p = '/';

        part = p + 1;
    }

    retval = true;

error:
    free(mypath);
    return retval;
}

bool broker_process_stop(amxd_object_t* object) {
    amxd_object_t* brokers = amxd_dm_findf(mqttbroker_get_dm(), "MQTTBroker.Broker.");
    amxp_subproc_t* process = NULL;
    bool ret = true;
    bool found = false;
    int retry = 5;

    amxd_object_for_each(instance, it, brokers) {
        amxd_object_t* instance = amxc_container_of(it, amxd_object_t, it);
        uint32_t pid = 0;

        if(is_listener(object, instance)) {
            if(!found) {
                pid = amxd_object_get_value(uint32_t, instance, "PID", NULL);
                found = true;

                process = amxp_subproc_find(pid);
                when_null(process, exit);

                while(retry && amxp_subproc_is_running(process)) {
                    SAH_TRACEZ_NOTICE(ME, "Stopping Mosquitto process");

                    amxp_subproc_kill(process, SIGKILL);
                    if(!amxp_subproc_wait(process, 1000)) {
                    }
                    retry--;
                }

                if(amxp_subproc_is_running(process)) {
                    SAH_TRACEZ_ERROR(ME, "Failed to stop Mosquitto process.");
                    ret = false;
                } else {
                    amxp_slot_disconnect(amxp_subproc_get_sigmngr(process), "stop", termination_callback);
                    termination_callback = NULL;
                    amxp_subproc_delete(&process);

                    if(!broker_process_unsetFW(object)) {
                        SAH_TRACEZ_WARNING(ME, "Failed to unset firewall");
                    }
                }
            }
exit:
            if(ret) {
                broker_clean_files(instance);
                update_param_string(instance, "Status", "Disabled");
            }
        }
    }
    return ret;
}

static bool broker_process_go(amxd_object_t* object) {
    amxp_subproc_t* process_mqttbroker = NULL;
    amxd_object_t* brokers = amxd_dm_findf(mqttbroker_get_dm(), "MQTTBroker.Broker.");
    int32_t fd_stdout = -1;
    int32_t fd_stderr = -1;
    int pid = 0;
    bool ret = false;

    char* confFile = NULL;

    if(amxp_subproc_new(&process_mqttbroker) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to create process");
        return false;
    }

    amxp_slot_connect(amxp_subproc_get_sigmngr(process_mqttbroker), "stop", NULL, slot_proc_stop, NULL);

    fd_stdout = amxp_subproc_open_fd(process_mqttbroker, STDOUT_FILENO);
    fd_stderr = amxp_subproc_open_fd(process_mqttbroker, STDERR_FILENO);

    if((fd_stdout == -1) || (fd_stderr == -1)) {
        SAH_TRACEZ_ERROR(ME, "Failed to open file descriptor.");
        goto exit;
    }

    confFile = amxd_object_get_value(cstring_t, object, "ConfFile", NULL);
    bool ok_process = amxp_subproc_start(process_mqttbroker, (char*) "mosquitto", "-c", confFile, NULL);
    free(confFile);

    if(ok_process) {
        SAH_TRACEZ_ERROR(ME, "Failed to fork the process");
        goto exit;
    }

    pid = (int) amxp_subproc_get_pid(process_mqttbroker);
    when_false_trace(pid > 0, exit, ERROR, "Failed to get PID of the process.");

    if(amxp_subproc_is_running(process_mqttbroker)) {
        ret = true;
    }
exit:
    amxd_object_for_each(instance, it, brokers) {
        amxd_object_t* instance = amxc_container_of(it, amxd_object_t, it);
        bool enable = amxd_object_get_value(bool, instance, "Enable", NULL);
        if((enable) && (is_listener(object, instance))) {
            if(ret) {
                update_param_uint32(instance, "PID", pid);
                update_param_string(instance, "Status", "Enabled");
            } else {
                update_param_string(instance, "Status", "Error");
            }
        }
    }
    if(!ret) {
        if(amxp_subproc_is_running(process_mqttbroker)) {
            broker_process_stop(object);
        }
        amxp_subproc_delete(&process_mqttbroker);
    }

    return ret;
}

bool broker_process_start(amxd_object_t* object) {
    SAH_TRACEZ_NOTICE(ME, "Starting Mosquitto process");
    uint32_t pid = amxd_object_get_value(uint32_t, object, "PID", NULL);

    if(pid) {
        SAH_TRACEZ_INFO(ME, "Broker already running");
        return true;
    }

    if(!broker_process_checkDir(MOSQUITTO_CONF_PATH)) {
        SAH_TRACEZ_ERROR(ME, "Configuration directory failure '%s'", MOSQUITTO_CONF_PATH);
        return false;
    }

    if(check_if_conf_file_exists(object)) {
        if(unlink(amxd_object_get_value(cstring_t, object, "ConfFile", NULL)) != 0) {
            SAH_TRACEZ_ERROR(ME, "Unable to remove mosquitto configuration");
        }
    }

    if(!broker_process_writeConfig(object)) {
        SAH_TRACEZ_ERROR(ME, "Failed to write mosquitto configuration");
        return false;
    }

    if(!broker_process_setFW(object)) {
        SAH_TRACEZ_ERROR(ME, "Failed to set firewall");
        return false;
    }

    if(!broker_process_go(object)) {
        SAH_TRACEZ_ERROR(ME, "Failed to start Mosquitto process");
        return false;
    }

    SAH_TRACEZ_INFO(ME, "Started mosquitto process");
    return true;
}
