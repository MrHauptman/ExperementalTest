TEMPLATE = subdirs

SUBDIRS += \
    common_files \
    client_config \
    server_logic \
    udp_logger

CONFIG += ordered
common_files.depends = common
client_config.depends = common
udp_logger.depends = common
