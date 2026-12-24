kb_dir = meson.current_source_dir()

keyboards += {
    'mikiby-y75' : {
        'dir' : kb_dir,
        'platform' : 'sh68f90',
        'icp_part' : 'sh68f90a',  # the part name sinodude programs it as, over ICP
        # sinowisp has no profile for it; the Hi75C Pro's matches (same MCU, IDs and ISP)
        'sinowisp_device' : 'leobog-hi75c-pro',
        'src' : files(
            'user_matrix.c',
            'user_init.c',
            'user_sleep.c',
            'kb.c',
            'encoder.c',
        ),
        'boot_src' : files('user_matrix.c', 'user_init.c'),
        'layouts' : {
            'default' : {
                'dir' : kb_dir / 'layouts/default',
                'src' : files(
                    'layouts/default/indicators.c',
                    'layouts/default/layout.c',
                ),
            },
            # LED bring-up: fixed test patterns selected with Fn+0..8
            'ledtest' : {
                'dir' : kb_dir / 'layouts/ledtest',
                'src' : files(
                    'layouts/ledtest/indicators.c',
                    'layouts/ledtest/layout.c',
                ),
            },
        },
        'options' : {
            'vendor_id' : '0x258a',
            'product_id' : '0x010c',
            'manufacturer' : 'Mikiby',
            'product' : 'Y75',
            'wireless' : 'rf_uart',
            'led_rows' : '6',
            'led_cols' : '16',
            'led_cx2' : '15',
            'led_cy2' : '5',
            'via' : '1',
        },
    },
}
