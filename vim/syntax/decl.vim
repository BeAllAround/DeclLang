if exists("b:current_syntax")
  finish
endif

" start from JavaScript highlighting and indentation settings
runtime! syntax/javascript.vim
" runtime! indent/javascript.vim "borrows JavaScript's indentation
unlet! b:current_syntax

" then add what Decl has and JavaScript doesn't
syntax keyword declStorage decl
syntax keyword declFunc func
syntax keyword declBuiltin array namespace sys hash_table lambda print assert

highlight default link declStorage StorageClass
highlight default link declFunc Keyword
highlight default link declBuiltin Function


autocmd BufRead,BufNewFile *.decl setlocal shiftwidth=2 softtabstop=2 tabstop=2 expandtab cindent cinoptions=+0,p0,i0 wrap linebreak

" autocmd BufRead,BufNewFile *.decl set shiftwidth=2 softtabstop=2 expandtab cindent shiftwidth=2 softtabstop=2 tabstop=2 wrap linebreak

let b:current_syntax = "decl"
