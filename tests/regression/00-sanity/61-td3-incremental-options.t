Suppress backtrace with code locations, especially for CI.
  $ export OCAMLRUNPARAM=b=0

The space mode and the narrowing of globals of TD3 do not support incremental analysis.
  $ goblint --enable solvers.td3.space --disable solvers.td3.remove-wpoint --enable incremental.save 01-assert.c
  [Error] solvers.td3.space is incompatible with incremental analysis and the server
  Fatal error: exception Failure("Option error")
  [2]

  $ goblint --enable solvers.td3.space --disable solvers.td3.remove-wpoint --enable incremental.load 01-assert.c
  [Error] solvers.td3.space is incompatible with incremental analysis and the server
  Fatal error: exception Failure("Option error")
  [2]

  $ goblint --enable solvers.td3.space --disable solvers.td3.remove-wpoint --enable server.enabled 01-assert.c
  [Error] solvers.td3.space is incompatible with incremental analysis and the server
  Fatal error: exception Failure("Option error")
  [2]

  $ goblint --enable solvers.td3.narrow-globs.enabled --enable incremental.load 01-assert.c
  [Error] solvers.td3.narrow-globs.enabled is incompatible with incremental analysis and the server
  Fatal error: exception Failure("Option error")
  [2]

  $ goblint --enable solvers.td3.narrow-globs.enabled --enable server.enabled 01-assert.c
  [Error] solvers.td3.narrow-globs.enabled is incompatible with incremental analysis and the server
  Fatal error: exception Failure("Option error")
  [2]
