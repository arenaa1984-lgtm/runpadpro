# ARENA 3.4.1 dialog polish
- Removes native caption and nonclient frame from the existing account grid. The original Close button and Escape handler remain.
- Replaces the shared IDD_LICMAN white waiting dialog with a native dark ARENA panel and indeterminate animated progress bar. Both floating-account requests and copy-count checks retain their original timing, messages, and return values.
- No desktop HTML/CSS or WebView2 changes. Preserve any installed visual/hover fixes. Game artwork is not included in this revision.
- Validate success, all-busy, refresh, Escape, and no-network paths on a test PC; build success does not prove runtime behavior.
