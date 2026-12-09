# Development core

Follow the [canonical AI Development Core Vita policy](https://github.com/chiefuschrist/AI-Development-Core/blob/eac93508f01ae4c51f7c8420fd16104f96a0530e/platform/vita/TOOLCHAIN.md) and the REO [engineering policy](../ENGINEERING_POLICY.md), [agent instructions](../AGENTS.md) and [handoff workflow](../AI_WORKFLOW.md). The policy link targets the companion AI Development Core review commit and becomes available when that commit is published. Include both policy and project revisions in each task.

## REO requirements

- Target PCH-1000, ARMv7-A Cortex-A9 and NEON. Preserve the qualified VitaSDK GCC 15.2.0 inputs and relocation-retaining link used by INF02.
- Keep native GXM and the retained precompiled shader path as the project baseline. Qualify renderer changes on REO workloads.
- Preserve the standard three-core fallback. INF02 demonstrated completed CPU3 work, so enhanced-profile testing should address a new performance question with measured clocks and controlled input.
- Record the installed firmware and plugin state. The original PCH-1000 baseline reported 3.74, so device tooling documented only for 3.65 or PCH-2000 needs a separate compatibility decision before use on that baseline.
- Recover exact inputs through the [artifact index](../research/ARTIFACTS.md), [workspace guide](WORKSPACES.md) and [research recovery procedure](../RESEARCH_INDEX.md#recover-existing-research). Use the canonical policy for tool selection and compatibility criteria.
