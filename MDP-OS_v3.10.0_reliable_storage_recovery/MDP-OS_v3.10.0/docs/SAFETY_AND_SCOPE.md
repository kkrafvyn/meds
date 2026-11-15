# Safety and Scope Constraints

1. This repository is an engineering foundation and must not be connected to patients or used for diagnosis, treatment, triage or clinical decisions.
2. AI outputs are advisory/research data until the intended use, risk controls, model validation, clinical evidence and applicable regulatory path have been established.
3. Essential acquisition, deterministic checks and alarms must not depend on AI, network connectivity, cloud systems or patient-record services.
4. Loss of sensor contact, poor signal quality, stale data, clock failure and unknown states must be represented explicitly; never silently replace them with normal values.
5. A software event queue is not a medical alarm system. Product alarm behavior, independent hardware supervision, electrical safety, timing, priority, acknowledgement and fault response require separate designs and tests.
6. Do not enable irreversible security fuses or production secure-boot configuration until manufacturing provisioning and recovery procedures have been tested.
7. Do not claim IEC/ISO conformity, FDA authorization, WHO prequalification or clinical validation based on a successful firmware build.
8. Product-specific hazard analysis, requirements, traceability, verification and validation remain mandatory.
