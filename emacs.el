;;; $Id$


(defun my-save-and-compile ()
  (interactive "")
  (save-buffer 0)
  (compile "make"))


(defun my-save-and-compile ()
  (interactive "")
  (save-buffer 0)
  (compile "g++ -o str-int str-int.cc && ./str-int"))

;;; end of emacs.el
