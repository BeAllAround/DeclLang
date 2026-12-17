if exists("b:current_syntax")
  finish
endif

" start from JavaScript highlighting
runtime! syntax/javascript.vim
unlet! b:current_syntax

" then add what Decl has and JavaScript doesn't
syntax keyword declStorage decl
syntax keyword declFunc func
syntax keyword declBuiltin array namespace sys

highlight default link declStorage StorageClass
highlight default link declFunc Keyword
highlight default link declBuiltin Function

autocmd BufRead,BufNewFile *.decl set shiftwidth=2 softtabstop=2 expandtab cindent shiftwidth=2 softtabstop=2 tabstop=2 wrap linebreak

let b:current_syntax = "decl"
