# Contributor Guidelines

## AI/LLM Code Generation

This project can be said to generally share the sentiments of the following - please read:
* [Debian General Resolution: LLM Usage in Debian - Responsible Use of Generative AI](https://www.debian.org/vote/2026/vote_002#texte) - The resolution adopted in the Debian project

**Maintainers of this project will review pull requests and contributions for major bugs, idiosyncratic patterns, and malicious code.**

---

This project also derives some of the definitions from [Gamebanana AI Generated Content Policy](https://gamebanana.com/wikis/2175).

**In essence of the sentiments, contributors are responsible for all code that they bring to the project.** Please review any LLM generated code and be prepared to explain it in the course of review. Additionally, you are encouraged, but not required, to disclose when you have used LLM code generation and where in your contributions. Echoing [Gamebanana AI Generated Content Policy - Responsibility for AI-Assisted Code](https://gamebanana.com/wikis/2175#H2_18):

> Using AI to assist with programming does not transfer responsibility for the resulting code to the AI or its creators. You are responsible for the code you distribute and must ensure that it complies with our [conventions].
>
> You should review and understand AI-generated code before including it in your [contribution]. AI assistance does not excuse malicious, dangerous, nonfunctional, or otherwise [bad] code.

Be aware that AI/LLM code generation can reproduce copyrighted code, even well-trained, general purpose models to a rare extent. Echoing [Gamebanana AI Generated Content Policy - Third-Party Code](https://gamebanana.com/wikis/2175#H2_19):

> If AI reproduces or substantially incorporates identifiable code belonging to another person or project, the original source and author must be credited and its applicable license or redistribution requirements must be followed.
>
> Do not knowingly use AI as a means of disguising, rewriting, or otherwise circumventing the attribution or licensing requirements of another person's code.

The project definition for what is AI/LLM code generation echoes [Gamebanana AI Generated Content Policy - What Counts as AI Assistance?](https://gamebanana.com/wikis/2175#H2_21):

> Any use of AI that directly contributes to the code included in your [contributions] is considered AI assistance. This applies regardless of how minor or extensive the AI's involvement was.
>
> Examples include, but are not limited to:
>
> * Writing individual lines, functions, or entire blocks of code.
> * Debugging or correcting existing code.
> * Rewriting, optimizing, or refactoring existing code.
> * Reorganizing or restructuring code.
> * Translating code between programming or scripting languages.
> * Suggesting changes that are subsequently incorporated into the submitted code.
>
> Using AI only to explain programming concepts, identify which files to modify, or provide general information is indirect use and does not need to be disclosed or credited, provided the AI did not directly contribute to the code[.]

## New ConVar and ConCommand Naming

For all newly added ConVars and ConCommands, if they do not associate with an existing Con family:

ConVars that are only be set by the server or privileged operators should be prefixed with `sv_` - includes those with `FCVAR_REPLICATED`. ConVars that can only be set by the client should be prefixed with `cl_` - includes those with `FCVAR_USERINFO`.

ConCommands should be prefixed with `cmd_`. Specifically, commands affecting the client should be prefixed with `cmd_` and [privileged] commands to the server (e.g. many commands in the `mp_*` or `bot_*`/`tf_bot_*` families) should be prefixed with `cmd_sv_`.


## Documentation

All new code documentation should use Doxygen syntax.

Documentation comments should be formatted by using the triple-slash (`///`) comment syntax.