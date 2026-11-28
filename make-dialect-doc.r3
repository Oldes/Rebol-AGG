Rebol [
	title:   "Dialect reference generator"
	file:    %make-dialect-doc.r3
	purpose: {
		Generates the markdown reference of a dialect from its specification
		file (like agg-draw-specification.reb), so the documentation cannot
		drift from the specification.

		The output replaces the part of a README between these two lines
		(written there once by hand):

			<!-- dialect reference: begin -->
			<!-- dialect reference: end -->

		Usage:
			r3 make-dialect-doc.r3 README.md draw-spec.reb path-spec.reb
	}
	notes: {
		Specification format:

			;; comment lines before the first section - the introduction
			;- Section title -----------------------------------
			name:                       ;; more set-words are aliases
			other-name: [
				"Description"           ;; one or more strings
				arg [                   ;; an argument:
					"Description"       ;;   optional
					type! "Description" ;;   alternatives: datatypes, 'keywords,
					'a 'b "Description" ;;   `+` (one or more), counts...
					[                   ;;   or a nested form:
						"Title"
						arg [...] ...
					]
					optional            ;;   the argument may be left out
				]
				/flag "Description"     ;; optional flags
			]
	}
]

;-- rendering ------------------------------------------------------------------

form-types: function [
	"Formats a run of types and keywords as an inline code"
	types [block!]
][
	out: copy ""
	foreach t types [
		unless empty? out [append out #" "]
		append out either word? t [form t][mold t]
	]
	ajoin ["`" out "`"]
]

emit-arg: function [
	"Appends an argument (and its alternatives) as a nested list"
	out    [string!]
	name   [word!]
	arg    [block!]
	indent [string!]
][
	opt?: to logic! find arg 'optional
	arg:  exclude-optional arg
	desc: if string? first arg [take arg]

	;; the alternatives: runs of types closed by their description, or forms
	alts:  copy []
	types: copy []
	foreach v arg [
		case [
			string? v [append/only alts reduce [types v]  types: copy []]
			block?  v [append/only alts v]
			true      [append types v]
		]
	]
	unless empty? types [append/only alts reduce [types none]]

	append out ajoin [indent "* `" name "`"]
	if opt? [append out " *(optional)*"]
	;; a single alternative goes on the same line
	if all [1 = length? alts  not desc  not form? alts/1] [
		append out ajoin [" " form-types alts/1/1]
		if alts/1/2 [append out ajoin [" " alts/1/2]]
		append out LF
		exit
	]
	if desc [append out ajoin [" " desc]]
	append out LF
	sub: join indent "  "
	foreach alt alts [
		either form? alt [
			emit-form out alt sub
		][
			append out ajoin [sub "* " form-types alt/1]
			if alt/2 [append out ajoin [" " alt/2]]
			append out LF
		]
	]
]

form?: func [
	"A nested form (its own title and arguments), not a run of types?"
	alt [block!]
][
	string? first alt
]

exclude-optional: func [blk [block!] /local b][
	b: copy blk
	remove-each v b [v = 'optional]
	b
]

emit-form: function [
	"Appends a nested form: its title, then its arguments"
	out    [string!]
	form   [block!]
	indent [string!]
][
	append out ajoin [indent "* " first form ":" LF]
	sub: join indent "  "
	parse next form [
		any [set name word! set arg block! (emit-arg out name arg sub)]
	]
]

syntax-of: function [
	"The command's usage line"
	name  [word!]
	spec  [block!]
][
	out: form name
	parse spec [
		any string!
		any [
			set w word! set arg block! (
				append out either find arg 'optional [ajoin [" [" w "]"]][join " " w]
			)
			| set r refinement! opt string! (append out ajoin [" [" mold r "]"])
		]
	]
	out
]

emit-command: function [
	"Appends one command (with its aliases)"
	out   [string!]
	names [block!]
	spec  [block!]
][
	append out "^/### "
	foreach n names [
		unless n = first names [append out " / "]
		append out ajoin ["`" to word! n "`"]
	]
	append out "^/^/"
	while [string? first spec] [append out ajoin [take spec "^/^/"]]
	append out ajoin ["```rebol^/" syntax-of to word! first names spec "^/```^/"]
	args: copy ""
	parse spec [
		any [
			set w word! set arg block! (emit-arg args w copy arg "")
			| set r refinement! set d opt string! (
				append args ajoin ["* `" mold r "` *(optional)*"]
				if d [append args join " " d]
				append args LF
			)
		]
	]
	unless empty? args [append out ajoin [LF args]]
]

;-- specification file ---------------------------------------------------------

dialect-doc: function [
	"Returns the markdown reference of one specification file"
	file [file!]
][
	text: read/string file
	hdr:  first load/header file
	out:  ajoin ["^/# " hdr/title LF]

	;; the introduction: the comment lines before the first section
	intro: copy ""
	foreach line split find/tail text "^/]" LF [
		if find/match line ";-" [break]
		either find/match line ";;" [
			append intro join trim/head copy skip line 2 #" "
		][
			unless empty? intro [append out ajoin [LF trim/tail intro LF]  clear intro]
		]
	]

	;; the commands before the first section (if any), then the sections;
	;; each part is loaded on its own (the comments are not loaded)
	emit-commands: [
		parse load code [
			any [
				copy names some set-word! set spec block!
				(emit-command out names copy spec)
			]
		]
	]
	parse find/tail text "^/]" [
		copy code [to "^/;-" | to end] (do emit-commands)
		any [
			"^/;-" copy title to LF
			copy code [to "^/;-" | to end]
			(
				title: trim copy title
				if pos: find title "---" [title: trim/tail copy/part title pos]
				append out ajoin ["^/## " title LF]
				do emit-commands
			)
		]
	]
	out
]

;-- README ---------------------------------------------------------------------

begin-mark: "<!-- dialect reference: begin -->"
end-mark:   "<!-- dialect reference: end -->"

update-readme: function [
	"Replaces the generated dialect reference in a README"
	readme [file!]
	specs  [block!] "Specification files"
][
	text: read/string readme
	unless all [
		b: find/tail text begin-mark
		e: find b end-mark
	][
		do make error! ajoin ["Markers not found in " mold readme ": " begin-mark " ... " end-mark]
	]
	doc: ajoin [
		LF "<!-- generated by make-dialect-doc.r3 from the specification files, do not modify! -->" LF
	]
	foreach spec specs [append doc dialect-doc spec]
	append doc LF
	change/part b doc e
	write readme text
	print ["Dialect reference updated:" mold readme]
]

;-- command line ---------------------------------------------------------------

args: any [system/script/args []]
if all [
	2 <= length? args
	readme: attempt [to-real-file first args]
][
	update-readme readme map-each f next args [to-real-file f]
]
