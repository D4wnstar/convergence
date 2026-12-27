# Project decisions

This folder contains records for important decisions taken during the design and development of the project. It follows the general practice of "architecture decision records" or "ADRs". Each file contains one decision, possibly still pending, alongside the problem it solves, motivation, pros and cons, as well as alternatives that were considered and discarded. Decision records should be informative and clear. Reading one should answer questions, not give you more of them.

Writing these records is time-consuming, so they should only be written for meaningful decisions. As a rule of thumb, a decision is worth writing a record over if it

- is hard to reverse;
- introduces or changes public API;
- adds, removes or significantly reorganizes components;
- adds or removes boundaries between components;
- adds or removes third-party dependencies;
- sets project-wide programming practices; and/or
- is likely to be questioned later.

Anything else can just be added directly. For example, changing `.clang-format` isn't worth a record. Rewriting how Convergence implements data I/O is.

Every record is a markdown file called `0123-name-of-decision.md`, with the numbers going in ascending order from 0001. You should copy `template.md` to start writing a new decision.

Once a record is finalized, it should not be modified. If the feature in question is changed in the future, a new decision should be written explaining why the old one no longer works. The old one should be marked as "Superseded by NNNN", where NNNN is new decision's number.
