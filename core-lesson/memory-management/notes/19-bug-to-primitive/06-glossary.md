# Lesson 19 — Glossary

| Term | One line | § |
|---|---|---|
| primitive ladder | bug → corruption → primitive → impact | 19.1 |
| memory corruption | you changed bytes you shouldn't (not yet control) | 19.1 |
| primitive | a reusable, parameterised capability | 19.1 |
| relative write | write near a known object (e.g. overflow into next field) | 19.1 |
| arbitrary write (write-what-where) | write a chosen value to a chosen address | 19.1/19.2 |
| arbitrary read | read a chosen address (leaks → defeats ASLR) | 19.1 |
| control-flow hijack | overwrite return addr / fn ptr / vtable → run chosen code | 19.1 |
| target | the address a primitive is aimed at to get impact | 19.1/19.2 |
| free-list poisoning | overwrite a freed chunk's `next` → malloc returns your address | 19.2 |
| fastbin/tcache poisoning | the glibc name for free-list poisoning | 19.2 |
| heap grooming | arranging allocations so the right chunks are adjacent/reused | 19.2 |
| ASan blindness (arena) | intra-pool overflow invisible to ASan (one allocation) | 19.2 |
| use-after-free (UAF) | using a pointer after free | 19.3 |
| type confusion | two types alias one allocation; write one, corrupt the other | 19.3 |
| vtable hijack | type-confuse attacker bytes over a vtable → virtual call diverts | 19.3 |
| quarantine / delayed reuse | don't reuse a freed block immediately (closes UAF window) | 19.3/19.4 |
| type-isolated heap | a block can only be reused by the same type (kills confusion) | 19.3/19.4 |
| safe-linking | `next ⊕ (slot>>12)` + range check → poisoned pointer rejected | 19.4 |
| canary (defeats overflow) | detects the corruption that poisoning relied on | 19.4 |
| defense in depth | stack defenses so the attacker must beat all of them | 19.4 |
| honest ceiling | state the primitive AND what still gates RCE (leak/target/NX) | 19.1/19.5 |
| responsible disclosure | report to the owner, authorized targets only | 19.5 |
