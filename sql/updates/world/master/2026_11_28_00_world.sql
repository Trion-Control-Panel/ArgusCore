DELETE FROM `command` WHERE `name` IN ('scenario', 'scenario info', 'scenario event', 'scenario advance', 'dev', 'dev as', 'dev target', 'dev mark');
INSERT INTO `command` (`name`, `help`) VALUES
('scenario', 'Syntax: .scenario $subcommand\nType .scenario to see the list of possible subcommands or .help scenario $subcommand to see info on subcommands'),
('scenario info', 'Syntax: .scenario info\nShows your current scenario, the active step and the game events that step waits for.'),
('scenario event', 'Syntax: .scenario event #gameEventId [#repeat]\nFires a game event from your character, up to 100 times, while you are in a scenario.'),
('scenario advance', 'Syntax: .scenario advance\nFires the game events the active scenario step waits for until the step completes. Steps that need kills, area triggers or other criteria are not affected.'),
('dev', 'Syntax: .dev $subcommand\nDeveloper helpers. Type .dev to see the list of possible subcommands or .help dev $subcommand to see info on subcommands'),
('dev as', 'Syntax: .dev as $playerName $command\nConsole only, needs Dev.Commands.Enable = 1. Runs the command through that player''s session, with that player''s account rights, and prints its output on the console.'),
('dev target', 'Syntax: .dev target $playerName spawn #spawnId | nearest #entry [#range] | none\nConsole only, needs Dev.Commands.Enable = 1. Sets the player''s target to a creature spawn, to the nearest creature of an entry (range 1-250, default 50), or clears it.'),
('dev mark', 'Syntax: .dev mark $text\nNeeds Dev.Trace.Enable = 1. Writes a marker line with the text into the developer trace.');
