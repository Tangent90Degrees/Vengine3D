project(
    'Vengine', 'cpp',
    version : '1.0.0',
    default_options : ['warning_level=3', 'cpp_std=c++20']
)

add_project_arguments('-mmacosx-version-min=27.2', language : 'cpp')
add_project_link_arguments('-mmacosx-version-min=27.2', language : 'cpp')

shader_dir = meson.current_source_dir() / 'shaders'
add_project_arguments('-DSHADER_DIR="@0@"'.format(shader_dir), language : 'cpp')

model_dir = meson.current_source_dir() / 'models'
add_project_arguments('-DMODEL_DIR="@0@"'.format(model_dir), language : 'cpp')

#volk_inc = include_directories('external/volk')
#vma_inc  = include_directories('external/vma')

glfw_dep   = dependency('glfw3')
vulkan_dep = dependency('vulkan')
glm_dep    = dependency('glm')

Vulkan = executable(
    'Vulkan',
    sources : [
        'src/main.cpp',
        'src/utils.h',
        'src/utils.cpp',
        'src/application.h',
        'src/application.cpp',
        'src/window.h',
        'src/window.cpp',
        'src/pipeline.h',
        'src/pipeline.cpp',
        'src/device.h',
        'src/device.cpp',
        'src/swap_chain.h',
        'src/swap_chain.cpp',
        'src/renderer.h',
        'src/renderer.cpp',
        'src/simple_render_system.h',
        'src/simple_render_system.cpp',
        'src/model.h',
        'src/model.cpp',
        'src/game_object.h',
        'src/game_object.cpp',
        'src/camera.h',
        'src/camera.cpp',
        'src/keyboard_movement_controller.h',
        'src/keyboard_movement_controller.cpp',
        'src/tiny_obj_loader.h'
    ],
    # include_directories : [volk_inc, vma_inc],
    dependencies : [glfw_dep, vulkan_dep, glm_dep],
    install : true
)

test('test', Vulkan)