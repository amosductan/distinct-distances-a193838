Work only inside the current folder. Use at most 4 GiB of memory. Don't look at anything outside this folder.

sources/ holds excerpts of OEIS A193838 and A271490 (names, terms, examples) and candidate.txt, a list of x,y points.
From those definitions alone, write your own checker in Python (standard library, exact integers). Then answer:
1. How many different points are in candidate.txt, and what is the smallest k x k square of lattice points holding them?
2. Are all the mutual distances different? How many pairs are there and how many different distances?
3. What does the candidate imply for A193838 and A271490, given only what the excerpts state? Say what is proved by
   the candidate alone and what also depends on a claim in the excerpts.
Test the checker first on example sets in the excerpts that should pass and on at least two broken sets that should fail.
Write check.py and REPORT.md (short, with the checker's real output).
