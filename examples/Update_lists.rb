#!/usr/bin/ruby
# Run this whenever an example is added, deleted, or renamed.
# Spaces in file names are forbidden.
progs1 = Dir['*.c.in']
progs2 = progs1.map{|f| f[0...-3]}
progs3 = progs2.map{|f| f[0...-2]}
File.open('configure_files.m4', 'w') {|fp|
  fp.print "AC_CONFIG_FILES([Makefile #{progs2.join(' ')}])\n"
}
File.open('Makefile_programs.am', 'w') {|fp|
  fp.print "noinst_PROGRAMS = #{progs3.join(' ')}\n"
  progs3.each{|prog|
    fp.print "#{prog}_SOURCES = #{prog}.c\n"
  }
  fp.print "FileBrowser_LDADD = $(LDADD) -lmagic\n"
}
File.open('Makefile_dist_examples.am', 'w') {|fp|
  manifest = Dir['*'] - Dir['*~'] - Dir['*.aside']
  manifest.map!{|f| 'examples/' + f}
  fp.print "dist_examples_DATA = #{manifest.join(' ')}\n"
}
