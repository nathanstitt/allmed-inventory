;;; $Id$


(defun my-save-and-compile ()
  (interactive "")
  (save-buffer 0)
  (compile "make -C /home/nas/code/palm/inventory/palm-app"))


(defun my-save-and-compile ()
  (interactive "")
  (save-buffer 0)
  (compile "g++ -o str-int str-int.cc && ./str-int"))

;;; end of emacs.el
