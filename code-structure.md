# Current plan

Before submission: search (case insensitive) 'todo' in all `.c` / `.h` files.

## Todo's

List high priority stuff here, delete when done.

- Single style of function names (all camelCase)
- MAYBE: move Makefile to project root? -> also add `out/`; we currently
	recompile everything every time.

## Headers

The names are placeholders. The bullet points describe the headers role.

- bmpheaders: contain the structs of bmp header  
	also move functions regarding metadata (ex.: img dimensions) here
- cli: used to parse and validate arguments

## Codestyle (WIP)

(Other than .clang-format)

- camelCase for: function, variables
- PascalCase for: struct, union
- All code english
- Comments should be actual sentences.
- Comments should be above code, not to the right or below
	(exceptions may apply, usually declarations):
	```c
	// Iterate all ... (idk, example)
	for () {...}
	for () {...} // This can be problematic in long lines.

	enum Version {
		V0, // This can be helpful.
		V1,
	};
	```
- (if necessary) Function explanations in multiline comments:
	```c
	/*
	Return struct image, or null if ... (idk, example)
	*/
	```
- Use types with strictly defined bit sizes (no int, long...;
	only int32_t, uint...)  
	generally: strictly defined over implementation defined
