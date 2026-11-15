# MDP-OS AI runtime increment (v2.7.0)

## What is implemented

- A bounded optimized-kernel registration contract for the existing int8 dense runtime.
- Per-layer dispatch to a registered target kernel, with scalar fallback only when the adapter returns `-ENOTSUP`. Any other adapter error aborts inference.
- Runtime counters for accelerated/scalar layers, inference count, and accelerator failures.
- A model-artifact descriptor with identity, version, payload length, input-schema version and expected SHA-256 digest.
- PSA SHA-256 verification of immutable embedded model payloads when the PSA credential/crypto option is enabled.

## Integration boundary

This release does **not** bundle TensorFlow Lite Micro, CMSIS-NN, Ethos-U, ESP-NN, or another vendor NPU SDK. The accelerator hook is an adapter ABI, not evidence that any accelerator has been ported or qualified. A target adapter must verify tensor dimensions, quantization parameters, alignment, scratch size and supported operators before registering. It must return `-ENOTSUP` for unsupported layers and a real error for execution faults.

The artifact verifier checks integrity against a supplied digest. It does not authenticate the source of a model. Production model delivery must bind the digest to a signed manifest verified by a separately provisioned trust anchor. Do not accept a digest supplied alongside an untrusted model.

## Safety constraints

- AI remains advisory and cannot replace deterministic signal acquisition, alarm logic, watchdogs or independent safety hardware.
- The scalar int8 runtime is not a TFLite interpreter and supports only its documented dense-layer representation.
- No clinical model, diagnostic accuracy, inference timing guarantee, accelerator support, or regulatory status is claimed.

## Target work still required

1. Port and pin a specific upstream TFLite Micro revision as an optional module, with a documented operator resolver and static arena sizing.
2. Implement exact-target CMSIS-NN or vendor-NPU adapters and verify quantization equivalence against a reference implementation.
3. Add signed model-manifest verification, model rollback policy and persistent version tracking.
4. Establish per-profile memory and latency budgets before enabling inference in a product profile.
