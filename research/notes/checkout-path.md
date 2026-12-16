# The length of the checkout's path can change the compiler's output (2026-12-16, cleanup eB)

**Fixed in the source the same day:** both places now have the cast described under "Cure". The rest explains why it is there; "Fails when"
means without it. A new class pointer converted to `bool` in GC 1.3.2 code needs the same care.

GC 1.3.2 compiles two functions differently when the directory it runs in has certain path lengths. The build runs it in
`build/reconstruction/units/<unit>/`, so a correct clone in an unlucky place fails with "Linked source sections differ from manifest".

| Function | Unit | Fails when the checkout's own path is this long (characters) |
| --- | --- | --- |
| `DoTargetCheck` (case 4) | bsbifunc | 11, 48, 84, 85, 121 |
| `CAttachableObject::AttachObject(CAnimObject*, int)` | attachobject | 41, 73, 74 among 10 to 105 |

Measured at 51ef67d6: one clone, bind-mounted at paths of each length, every unit's object compared with the others'. All 554 units, lengths 10 to
105; bsbifunc alone, 7 to 125. No other unit changed. The same length always gives the same result, and only the working directory counts:
relative source and include paths fail at the same lengths. `/home/kyle/workspace/moh-frontline` has 34 characters and never showed it.

**Cause, as far as seen:** both places convert a pointer to a class into a `bool` (`result = GetScript(...)`, `SetAttached(this)`). In the
failing object of DoTargetCheck the conversion (`neg; or; srwi`) is missing and the pointer itself is stored, which is wrong code. Why the path
matters isn't known; it looks like a comparison that depends on where the compiler's data lands in memory.

**Cure:** convert through `void*`: `result = (void*)GetScript(...)`, `SetAttached((void*)this)`. The code is the original's at every length
tested (7 to 125, both files). `!= 0` is stable too, but gives other code, and `(bool)` and `!!` fail like the plain form.
