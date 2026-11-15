# S05 — Embedded AI runtime

**Subsystem ID:** S05  
**Requirement prefix:** AI-  
**Master spec:** [MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md](../MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md)

## Purpose

Platform subsystem S05 (Embedded AI runtime) as defined for MDP-OS 4.0.

## Capabilities

- Common inference API
- TFLite Micro / supported runtime
- CMSIS-NN path
- ESP-NN path
- Quantized models
- Model signature verification
- Deploy/rollback
- Version/compatibility
- Preprocessing pipelines
- Edge scheduling
- Memory/CPU budgeting
- Latency monitoring
- Confidence/uncertainty
- OOD detection
- Output validation/safety boundaries
- Dataset/model provenance
- AI regression testing
- Non-authority over alarms/therapy

## Dependencies

S01, S02 preprocess, S10 model integrity; advisory to S03 only

## Existing interfaces (v3.14.0)

`mdp_ai.h, mdp_ai_micro.h, mdp_ai_preprocess.h, mdp_ai_model_deploy.h, mdp_ai_model_store.h`

## Maturity (v3.14.0)

scaffolded / host_tested contracts

## Acceptance tests

Host: preprocess/deploy/digest. Lab: latency budgets. ADR-0005 enforced.

## Non-goals

Product clinical clearance is not conferred by this subsystem existing. See ADR-0001 and register status rules.

## Related requirements

See `docs/release/REQUIREMENTS_REGISTER.csv` rows with prefix `AI-`.
