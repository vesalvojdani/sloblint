The remainder of a negative odd number is -1 in C.

  $ goblint --enable ana.sv-comp.functions --enable ana.int.interval --enable ana.int.congruence --enable witness.yaml.enabled --set witness.yaml.invariant-types '["loop_invariant"]' 87-congruence-negative-invariant.c > /dev/null 2>&1

  $ grep "%" witness.yml
        value: u % 2U == 1U
        value: x % 2 == 1 || x % 2 == -1
