# Named Requirements: <i>Trait</i> {#Trait}
<i>Trait</i> is a generalization of <i>UnaryTypeTrait</i> and <i>BinaryTypeTrait</i> in the standard library.

## Requirements
A class template or alias template `Tmpl` satisfies <i>Trait</i> if every instantiation of `Tmpl` either
1. fails in a SFINAE manner; or
2. produces an empty type (which indicates invalid inputs); or
3. produces a
   1. [<i>TypeResult</i>](Result.html), in which case `Tmpl` is a <i>TypeTrait</i>; or
   2. [<i>ValueResult</i>](Result.html), in which case `Tmpl` is a <i>ValueTrait</i>; or
   3. [<i>TraitResult</i>](Result.html), in which case `Tmpl` is a <i>MetaTrait</i>.

Every <i>Trait</i> belongs to one or more of the above categories.

## Remarks
A class template which rejects every combination of template parameters trivially belongs to all three categories.