project('cs5610', ['cpp', 'c'],
  version : '0.1',
  default_options : ['cpp_std=c++17'])

glfw_dep = dependency('glfw3', required: true)
gl_dep = dependency('gl', required: true)
assimp_dep = dependency('assimp', required: true)

glad_src = files('lib/glad/src/glad.c')

inc = include_directories('include', 'lib/glad/include/glad')

srcs = files(
  'src/main.cpp',
) + glad_src

executable('cs5610', srcs,
  include_directories: inc,
  dependencies: [glfw_dep, gl_dep, assimp_dep],
  install: false
)
