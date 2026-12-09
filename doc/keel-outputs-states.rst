.. _keel-outputs-states(1):

===================
keel-outputs-states
===================

-----------------------------------
Inspect keel's saved outputs states
-----------------------------------

SYNOPSIS
--------
|   **keel-outputs-states** [OPTIONS...]


DESCRIPTION
-----------

``keel-outputs-states`` is a tool to list the saved outputs states
known to ``keel``. These states are updated by keel whenever the
output configuration changes and applied when ``keel`` detects that
specific set of outputs.

Note that output configuration in ``keel.ini`` (or fallback ``phoc.ini``) always takes precedence
over saved outputs states.

OPTIONS
-------

``-h``, ``--help``
   Print help and exit
``-d``, ``--db FILENAME``
   Path to the saved outputs states database file. If omitted keel's
   built in default will be used
``-r``, ``--raw``
   Use raw output, useful when processing the output in scripts
``--list``
   List the identifiers of the outputs states in the database. The returned
   identifiers are based on ``wlroots`` output descriptions
``-show=IDENTIFIER``
   Show the saved output state details for the given identifier

EXAMPLES
--------

Get current list of identifiers:

::

    $ keel-outputs-states --list
    Identifiers
    -----------
    …
    '(null) (null) (DSI-1)'
    …

Get the details for the identifier ``(null) (null) (DSI-1)``:

::

    $ keel-outputs-states --show '(null) (null) (DSI-1)'
    (null) (null) (DSI-1)
    ---------------------
      Enabled: yes
         Mode: 1080x2340@60000000.00
        Scale: 2.500000
    Transform: normal

See also
--------

``keel(1)``
