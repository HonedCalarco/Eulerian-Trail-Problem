project(
  'eulerian-trail',
  'cpp',
  version: '0.1.0',
  meson_version: '>=1.3.0',
  default_options: [
    'cpp_std=c++23',
    'warning_level=3',
  ],
)

executable(
  'eulerian-trail',
  'src/main.cpp',
  'src/graph.cpp',
  'src/generator.cpp',
  'src/fleury.cpp',
  'src/hierholzer.cpp',
  install: true,
)

# Report: `meson compile -C build report` -> build/report.pdf
pandoc = find_program('pandoc', required: false)
if pandoc.found()
  custom_target(
    'report',
    input: 'report/report.md',
    output: 'report.pdf',
    command: [
      pandoc, '@INPUT@',
      '-H', files('report/header.tex'),
      '--resource-path', meson.current_source_dir() / 'report',
      '-o', '@OUTPUT@',
    ],
    depend_files: files('report/header.tex'),
  )
endif
