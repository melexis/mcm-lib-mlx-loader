idf_component_register(
    SRCS "src/mlx_loader_err.cpp"
         "src/mlx_loader.cpp"
         "src/mlx_loader_812xy.cpp"
         "src/mlx_loader_base.cpp"
         "src/mlx_loader_camcu.cpp"
         "src/mlx_loader_command.cpp"
         "src/mlx_loader_mulan2.cpp"
         "src/mlx_loader_mulan3.cpp"
         "src/mlx_loader_mulan_base.cpp"
         "src/mlx_loader_transport_layer.cpp"
         "src/utilities.cpp"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "src"
    REQUIRES fast_comm
             intelhex
             lin_master
             mlx_chip
             mlx_crc
    PRIV_REQUIRES pthread
)
