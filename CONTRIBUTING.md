# Contributing to Openbox

Thank you for your interest in contributing to Openbox!

Openbox is a lightweight, highly configurable window manager for the X Window System.

It has a long development history and an established design philosophy centered on efficiency, flexibility and reliability.

With our continuation efforts, the project continues to evolve, with an emphasis on preserving its heritage while modernizing its implementation.

We welcome contributions that help improve Openbox, whether they involve bug fixes, code improvements, documentation, testing or any other constructive enhancements.

## Before contributing

For substantial changes, open an issue or start a discussion before beginning work.

This will help establish whether a proposed change fits into the project's philosophy and development direction.

Small issues, bug fixes, and documentation corrections can generally be submitted directly for review.

When proposing a change:

- Briefly explain the improvement and how it will enhance Openbox.
- Identify any relevant sections of the source code and any external dependencies that require pulling in.
- Consider the impact on existing functionality and compatibility.

## Development principles

Contributions should consider the following principles:

- **Preserve the heritage:** Openbox has an established identity and design philosophy. Improvements should build upon that foundation.
- **Modernize thoughtfully:** Modernization should improve the source code without compromising its established architecture and the user experience.
- **Keep it efficient:** Avoid unnecessary complexity, resource consumption and dependencies, unless you can justify otherwise.
- **Maintain reliability:** Changes should be carefully considered before being implemented, tested and reviewed.
- **Respect existing architecture:** Prefer coherent improvements that fit the surrounding source code and ownership conventions.
- **Keep the code maintainable:** Write clear, consistent code that can be interpreted, understood and maintained by others.

## Code contributions

When submitting code:

- Keep changes focused and avoid unrelated modifications.
- Follow the conventions and coding style of the surrounding source.
- Include appropriate safeguards and error handling.
- Avoid introducing unnecessary dependencies.
- Remove (or comment out if it remains useful) debugging code.
- Update relevant documentation if there are significant behavior or functionality changes.

Ensure that your changes compile successfully using the existing build pipeline before submitting them.

## Testing

Contributors should test their changes as much as reasonably possible.

At a minimum:

- Verify that the project compiles successfully.
- Execute the functionality affected by the changes.
- Check for regressions in existing behavior.
- Include any useful or relevant testing notes in your pull request.

If a change cannot be tested in a particular environment, state that explicitly.

## Documentation contributions

Documentation improvements are always welcome.

Please aim for clear, accurate and concise documentation that reflects the actual behavior of the software and the user experience.

Changes to command arguments, configuration, user-facing functionality or build procedures should include corresponding documentation updates.

## Submitting changes

Pull requests should:

- Have a clear and simple title.
- Explain what has changed and why.
- Reference any related issue(s).
- Describe the testing environment and tests performed.
- Identify any limitations and unresolved concerns.

Keep pull requests focused, as smaller, self-contained contributions are generally easier to review and maintain.

Not all changes are automatically accepted, and maintainers may request further clarification, revisions or additional testing before accepting a contribution.

## Reporting bugs

When reporting a bug, always provide:

- The Openbox version.
- The operating system and environment.
- The behavior you expected compared with the behavior you observed.
- Steps you followed to reproduce the issue.
- Relevant error messages, logs or screenshots, where available.

## Final note

Openbox is an ongoing software project with a history worth preserving and a future worth developing.

Contributions that respect its foundations while helping it move forward are always appreciated.

Thank you for helping make Openbox better.
