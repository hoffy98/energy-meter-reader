target_sources(app PRIVATE 
    Client.cpp
    Server.cpp
)
add_subdirectory(Endpoints)
add_subdirectory(Resources)

## Linker settings for HTTP::Server
zephyr_linker_sources(SECTIONS sections-rom.ld)

zephyr_linker_section(NAME http_resource_desc_http_service_descriptor
                      KVMA RAM_REGION GROUP RODATA_REGION
                      SUBALIGN ${CONFIG_LINKER_ITERABLE_SUBALIGN})