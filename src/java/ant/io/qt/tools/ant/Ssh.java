/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
**
** GNU Lesser General Public License Usage
** Alternatively, this file may be used under the terms of the GNU Lesser
** General Public License version 2.1 as published by the Free Software
** Foundation and appearing in the file LICENSE.LGPL included in the
** packaging of this file.  Please review the following information to
** ensure the GNU Lesser General Public License version 2.1 requirements
** will be met: http://www.gnu.org/licenses/old-licenses/lgpl-2.1.html.
**
** GNU General Public License Usage
** Alternatively, this file may be used under the terms of the GNU
** General Public License version 3.0 as published by the Free Software
** Foundation and appearing in the file LICENSE.GPL included in the
** packaging of this file.  Please review the following information to
** ensure the GNU General Public License version 3.0 requirements will be
** met: http://www.gnu.org/copyleft/gpl.html.
**
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/

package io.qt.tools.ant;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Map;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.PropertyHelper;

/**
 * Cross host <code>ssh:[user@]host[:port]</code>: runs commands on a remote machine (key authentication, no
 * password prompt). Uses a working directory on the host that mirrors this source tree
 * (&lt;workdir@&lt;spec&gt;, default ~&gt;/&lt;name of this tree&gt;-&lt;id&gt;, see {@link CrossHost#workdirName(java.io.File)},
 * created if missing); files are synchronized by rsync over ssh if a local rsync is available
 * (not on Windows), otherwise by tar streams over ssh.
 * <p>
 * Hosts are POSIX systems (Linux, macOS) or Windows with OpenSSH (e.g. a windows-arm64 test device): a Windows host
 * is detected once (no uname, PowerShell reports Win32NT) and every operation runs as a PowerShell script there;
 * files are transferred by its tar.exe (Windows 10 1803 or later), the working directory defaults to %USERPROFILE%.
 */
final class Ssh extends CrossHost {
	private static final boolean WINDOWS = System.getProperty("os.name", "").toLowerCase().startsWith("windows");
	private final String target;
	private final String port;

	Ssh(String address) {
		int idx = address.lastIndexOf(':');
		if(idx>0 && address.substring(idx+1).matches("\\d+")) {
			this.target = address.substring(0, idx);
			this.port = address.substring(idx+1);
		}else {
			this.target = address;
			this.port = null;
		}
	}

	@Override
	String url() {
		return "ssh:" + target + (port==null ? "" : ":" + port);
	}

	/** No Windows-accessible file system of the host. */
	@Override
	String fsroot() {
		return null;
	}

	private static File sshExecutable;

	/** The ssh client found in PATH (ssh.exe on Windows). */
	static synchronized File sshExecutable() {
		if(sshExecutable==null) {
			String path = System.getenv("PATH");
			if(path==null)
				path = System.getenv("Path");
			if(path!=null) {
				for(String dir : path.split(File.pathSeparator)) {
					if(dir.isEmpty())
						continue;
					File file = new File(dir.replace("\"", ""), WINDOWS ? "ssh.exe" : "ssh");
					if(file.isFile()) {
						sshExecutable = file.getAbsoluteFile();
						break;
					}
				}
			}
			if(sshExecutable==null)
				throw new BuildException("ssh hosts need an ssh client in PATH (" + (WINDOWS ? "ssh.exe, e.g. the Windows feature OpenSSH client" : "ssh") + ")");
		}
		return sshExecutable;
	}

	/**
	 * ssh client with options: batch mode (never prompt), keep-alive, connect timeout. ServerAlive* only watches
	 * an established session; a connection hanging before (TCP connected, but no server banner, e.g. with many
	 * parallel connections to a Windows sshd) would wait forever without ConnectTimeout, which also limits the
	 * banner exchange: ssh then fails with exit code 255, which the callers retry.
	 */
	private List<String> ssh() {
		List<String> command = new ArrayList<>();
		command.add(sshExecutable().getAbsolutePath());
		command.addAll(Arrays.asList("-o", "BatchMode=yes", "-o", "ConnectTimeout=30", "-o", "ServerAliveInterval=30", "-o", "ServerAliveCountMax=4"));
		if(port!=null) {
			command.add("-p");
			command.add(port);
		}
		return command;
	}

	/** Connects without keep-alive options and runs exit (understood by sh, cmd and PowerShell). */
	@Override
	boolean isReachable(int timeoutSeconds) {
		List<String> command = new ArrayList<>();
		try {
			command.add(sshExecutable().getAbsolutePath());
		} catch (BuildException e) {
			return false;
		}
		command.addAll(Arrays.asList("-o", "BatchMode=yes", "-o", "ConnectTimeout=" + timeoutSeconds));
		if(port!=null) {
			command.add("-p");
			command.add(port);
		}
		command.add(target);
		command.add("exit");
		// ConnectTimeout covers the connection, the rest (key exchange, login) gets the same time again
		return runQuietly(command, 2*timeoutSeconds)==0;
	}

	/**
	 * The remote command line as process argument. On Windows the argument goes through the command line of
	 * ssh.exe, which Java does not escape for embedded double quotes: quotes (and backslashes before them) are
	 * escaped as the C runtime of ssh.exe expects, so that the remote shell receives the command unchanged.
	 */
	static String commandLineArgument(String commandLine) {
		if(!WINDOWS || commandLine.indexOf('"')<0)
			return commandLine;
		StringBuilder sb = new StringBuilder();
		int backslashes = 0;
		for(char c : commandLine.toCharArray()) {
			if(c=='\\') {
				++backslashes;
				continue;
			}
			if(c=='"') {
				for(int i=0; i<backslashes*2+1; ++i)
					sb.append('\\');
			}else {
				for(int i=0; i<backslashes; ++i)
					sb.append('\\');
			}
			backslashes = 0;
			sb.append(c);
		}
		for(int i=0; i<backslashes; ++i)
			sb.append('\\');
		return sb.toString();
	}

	/** Quotes for the remote POSIX shell. */
	static String quote(String text) {
		return "'" + text.replace("'", "'\\''") + "'";
	}

	// ------------------------------------------------------------------ Windows hosts
	//
	// OpenSSH for Windows starts commands with cmd.exe or PowerShell (whichever is its default shell); the
	// operations of this class are POSIX shell scripts. On a Windows host each operation runs as a PowerShell
	// script instead, passed as -EncodedCommand (no quoting through ssh and cmd.exe); files are transferred by
	// the tar.exe of Windows (bsdtar, Windows 10 1803 or later), binary streams are copied by .NET streams.
	// Paths on a Windows host are written with '/' (accepted by PowerShell, tar and Java).

	private static final Map<String,Boolean> windowsHosts = new java.util.concurrent.ConcurrentHashMap<>();

	/**
	 * Whether the host runs Windows (no POSIX shell): determined once per JVM (or given by {@link #knownSystem}).
	 * PowerShell is asked first: a Windows host may have a uname (Git for Windows, MSYS) in its PATH. If neither
	 * answers (e.g. the connection fails), the build fails instead of assuming a POSIX host.
	 */
	boolean isWindowsHost() {
		return windowsHosts.computeIfAbsent(url(), key->{
			String platform = run("powershell -NoProfile -NonInteractive -Command [Environment]::OSVersion.Platform", false);
			if(platform.contains("Win32NT"))
				return true;
			String posix = run("uname -s", false).trim();
			if(posix.matches("(?s)(Linux|Darwin|FreeBSD|NetBSD|OpenBSD|DragonFly|SunOS|AIX|CYGWIN|MINGW|MSYS).*"))
				return false;
			throw new BuildException("Unable to determine the operating system of " + url() + " (neither PowerShell nor uname answered): "
					+ (posix.isEmpty() ? platform.trim() : posix));
		});
	}

	/** Sets the operating system of a host determined elsewhere (e.g. by the ant run starting a test launcher). */
	static void knownSystem(String url, boolean windows) {
		windowsHosts.putIfAbsent(url, windows);
	}

	/** Attempts of an ssh call failing to connect (exit code 255), e.g. many parallel test launchers (sshd MaxStartups). */
	private static final int CONNECT_ATTEMPTS = 6;

	/** Quotes for PowerShell (single quotes). */
	static String psQuote(String text) {
		return "'" + text.replace("'", "''") + "'";
	}

	/** Prelude of PowerShell scripts: errors stop the script, output is UTF-8, no progress output. */
	private static final String PS_PRELUDE = "$ProgressPreference='SilentlyContinue'; $ErrorActionPreference='Stop'; "
			+ "[Console]::OutputEncoding=New-Object Text.UTF8Encoding $false; ";

	/** Command line running a PowerShell script on a Windows host. */
	static String psCommandLine(String script) {
		byte[] utf16 = (PS_PRELUDE + script).getBytes(StandardCharsets.UTF_16LE);
		// -InputFormat None: PowerShell does not consume standard input, which belongs to the program it starts
		return "powershell -NoProfile -NonInteractive -InputFormat None -ExecutionPolicy Bypass -EncodedCommand "
				+ java.util.Base64.getEncoder().encodeToString(utf16);
	}

	/** Runs a POSIX shell script, or on a Windows host the PowerShell script, and returns the output. */
	String run(String posixScript, String psScript, boolean failOnError) {
		return isWindowsHost() ? run(psCommandLine(psScript), failOnError) : run(posixScript, failOnError);
	}

	/** Whether a path of the host is absolute (POSIX or Windows drive). */
	static boolean isAbsoluteHostPath(String path) {
		return path.startsWith("/") || path.matches("^[A-Za-z]:[\\\\/].*");
	}

	/**
	 * PowerShell: $alive is a script block that is false as soon as one of the processes this script was started
	 * by (the shell of the ssh session and the session itself) has exited. Windows OpenSSH ends only the shell of a
	 * broken connection, not its children, which then wait forever for standard input; {@link #psPipe} checks it
	 * every 5 seconds and ends the program.
	 */
	private static final String PS_ALIVE = "$anc=@(); $id=$PID; for($i=0; $i -lt 4; ++$i){ "
			+ "$id=(Get-CimInstance Win32_Process -Filter \"ProcessId=$id\" -ErrorAction SilentlyContinue).ParentProcessId; "
			+ "if(-not $id){ break }; $pr=Get-Process -Id $id -ErrorAction SilentlyContinue; if(-not $pr){ break }; "
			+ "$anc+=$pr; if($pr.ProcessName -like 'sshd*'){ break } }; "
			+ "$alive={ foreach($a in $anc){ if($a.HasExited){ return $false } }; return $true }; ";

	/** Seconds without any transferred data after which a transfer script on a Windows host gives up. */
	private static final int PS_IDLE_LIMIT = 600;

	/**
	 * PowerShell script running a native program that inherits the standard input and output of the ssh session
	 * (binary streams, e.g. a tar archive); exits with the program's exit code. PowerShell itself never reads or
	 * writes the data: reading standard input in Windows PowerShell 5.1 under sshd runs at a few KB/s (1 MB took
	 * 440 s, the same data into tar.exe 0.5 s). Every 5 seconds the program is ended if the ssh session is gone
	 * (see {@link #PS_ALIVE}) or its I/O counters did not change for {@link #PS_IDLE_LIMIT} seconds: the sshd of
	 * Windows keeps the session of a killed client (and so the shell and its parents) for up to two hours.
	 */
	private static String psPipe(String program, String arguments, String workingDirectory) {
		StringBuilder sb = new StringBuilder(PS_ALIVE);
		sb.append("$psi=New-Object Diagnostics.ProcessStartInfo ").append(psQuote(program)).append("; ");
		sb.append("$psi.Arguments=").append(psQuote(arguments)).append("; ");
		if(workingDirectory!=null)
			sb.append("$psi.WorkingDirectory=").append(psQuote(workingDirectory)).append("; ");
		sb.append("$psi.UseShellExecute=$false; ");
		sb.append("$p=[Diagnostics.Process]::Start($psi); ");
		sb.append("$last=-1; $idle=0; while(-not $p.WaitForExit(5000)){ ");
		sb.append("$c=Get-CimInstance Win32_Process -Filter \"ProcessId=$($p.Id)\" -ErrorAction SilentlyContinue; ");
		sb.append("$io=[long]$c.ReadTransferCount+[long]$c.WriteTransferCount; ");
		sb.append("if($io -eq $last){ $idle+=5 }else{ $idle=0; $last=$io }; ");
		sb.append("if(-not (& $alive) -or $idle -ge ").append(PS_IDLE_LIMIT).append("){ try{ $p.Kill() }catch{}; exit 125 } }; ");
		sb.append("$p.WaitForExit(); exit $p.ExitCode");
		return sb.toString();
	}

	/** PowerShell: deletes the files named in a list file (NUL separated, UTF-8) below a directory, then the list. */
	private static String psDeleteListed(String hostDir, String listFile) {
		return "$l=" + psQuote(listFile) + "; $names=[IO.File]::ReadAllText($l,[Text.Encoding]::UTF8).Split([char]0); "
				+ "foreach($n in $names){ if($n){ $f=Join-Path " + psQuote(hostDir) + " $n; "
				+ "if(Test-Path -LiteralPath $f -PathType Leaf){ Remove-Item -LiteralPath $f -Force } } }; "
				+ "Remove-Item -LiteralPath $l -Force -ErrorAction SilentlyContinue";
	}

	/** Paths below the local root go to the working directory, with '/' as separator. */
	@Override
	String toHostPath(String text) {
		if(text==null || workdir==null)
			return text;
		String root = localRoot.getAbsolutePath();
		String result = text;
		for(String variant : new String[] {root, root.replace('\\', '/')}) {
			int idx;
			while((idx = indexOfIgnoreCase(result, variant))>=0) {
				int end = idx + variant.length();
				// the rest of the path up to a separator of the argument (blank, ',', ';', '=' or quote)
				int stop = end;
				while(stop<result.length() && " ,;\"'=".indexOf(result.charAt(stop))<0)
					++stop;
				result = result.substring(0, idx) + workdir + result.substring(end, stop).replace('\\', '/') + result.substring(stop);
			}
		}
		return result;
	}

	private static int indexOfIgnoreCase(String text, String part) {
		return text.toLowerCase().indexOf(part.toLowerCase());
	}

	/** Remote shell command line: cd, environment and command, all quoted. */
	String remoteCommandLine(File directory, Map<String,String> environment, List<String> command) {
		StringBuilder sb = new StringBuilder();
		if(directory!=null)
			sb.append("cd ").append(quote(toHostPath(directory.getAbsolutePath()))).append(" && ");
		if(environment!=null && !environment.isEmpty()) {
			sb.append("env");
			for(Map.Entry<String,String> entry : environment.entrySet())
				sb.append(' ').append(quote(entry.getKey() + "=" + posixPathList(toHostPath(entry.getValue()))));
			sb.append(' ');
		}
		for(int i=0; i<command.size(); ++i) {
			if(i>0)
				sb.append(' ');
			sb.append(quote(posixPathList(toHostPath(command.get(i)))));
		}
		return sb.toString();
	}

	/**
	 * Path lists of this Windows machine (class path, io.qt.pluginpath, ...) for a POSIX host: ';' before a path
	 * of the working directory becomes ':' (toHostPath stops at ';' and leaves it). Elements outside the source tree
	 * are staged into it before (CrossHostLauncher.stageClasspath), so all elements of a list are such paths.
	 */
	private String posixPathList(String argument) {
		if(!WINDOWS || workdir==null || argument==null)
			return argument;
		return argument.replace(";" + workdir, ":" + workdir);
	}

	@Override
	List<String> command(File directory, Map<String,String> environment, List<String> command) {
		List<String> result = ssh();
		result.add(target);
		if(isWindowsHost()) {
			// a PowerShell script; long ones (e.g. a test JVM with a long class path) as a script file on the host,
			// since cmd.exe limits command lines to 8191 characters
			String script = psRemoteScript(directory, environment, command);
			String commandLine = psCommandLine(script);
			if(commandLine.length()>7000) {
				if(workdir==null)
					throw new BuildException("Running long commands on " + url() + " needs its working directory");
				String file = workdir + "/.qtjambi/cmd-" + Integer.toHexString(script.hashCode()) + ".ps1";
				writeFile(file, PS_PRELUDE + script);
				// quoted: the working directory may contain spaces (e.g. a home directory)
				commandLine = "powershell -NoProfile -NonInteractive -InputFormat None -ExecutionPolicy Bypass -File \"" + file + "\"";
			}
			result.add(commandLineArgument(commandLine));
		}else {
			result.add(commandLineArgument(remoteCommandLine(directory, environment, command)));
		}
		return result;
	}

	/** PowerShell version of {@link #remoteCommandLine}: directory, environment, native call, its exit code. */
	/**
	 * Windows host: the command line running a command in the interactive session of the user (the ssh user,
	 * logged on e.g. by RDP or at the console) instead of session 0 of the ssh service, which has no desktop:
	 * windows are visible there and Qt gets the graphics driver of that session. A scheduled task (logon type
	 * interactive, deleted afterwards) runs a batch file writing the output and exit code to files, which this
	 * command passes on (output while it runs). Without such a session the command runs in session 0 as before.
	 * The task's processes are ended when the ssh session is gone (see {@link #PS_ALIVE}).
	 */
	List<String> interactiveCommand(File directory, Map<String,String> environment, List<String> command) {
		return interactiveCommand(directory, environment, command, newTaskId());
	}

	/** Identifier of an interactive command: local start time (hexadecimal milliseconds) and a random part. */
	static String newTaskId() {
		return Long.toHexString(System.currentTimeMillis()) + "-" + Long.toHexString(System.nanoTime() & 0xffffff);
	}

	/**
	 * File the interactive command with this identifier creates on the host as its first action (removed at its
	 * end): if it is missing a while after the start, the command never ran (the ssh connection hangs), see
	 * CrossHostLauncher. Null without working directory (no marker is written then).
	 */
	String taskStartedFile(String id) {
		return workdir==null ? null : workdir + "/.qtjambi/task-" + id + ".started";
	}

	/** Age (milliseconds) from which a scheduled task QtJambiTest-* that is not running is a leftover and deleted. */
	private static final long STALE_TASK_AGE = 10*60*1000L;

	List<String> interactiveCommand(File directory, Map<String,String> environment, List<String> command, String id) {
		if(workdir==null)
			return command(directory, environment, command);
		String base = workdir + "/.qtjambi/task-" + id;
		String script = base + ".ps1", batch = base + ".cmd", out = base + ".out", exit = base + ".exit", started = taskStartedFile(id);
		writeFile(script, PS_PRELUDE + psRemoteScript(directory, environment, command));
		// cmd redirects bytes (PowerShell would turn the JVM's stderr into error records)
		writeFile(batch, "@echo off\r\n"
				+ "powershell.exe -NoProfile -NonInteractive -InputFormat None -ExecutionPolicy Bypass -File \"" + script.replace('/', '\\') + "\" > \"" + out.replace('/', '\\') + "\" 2>&1\r\n"
				// in parentheses: "echo 0> file" would redirect handle 0 instead of writing the digit
				+ "(echo %ERRORLEVEL%)> \"" + exit.replace('/', '\\') + "\"\r\n");
		String control = "$started=" + psQuote(started) + "; try { [IO.File]::WriteAllText($started, '') } catch { }; "
				// leftovers of commands whose control script was ended before its finally (broken connection, ended
				// launcher): tasks not running whose identifier is older than STALE_TASK_AGE (local time of the
				// identifier, the host's clock may differ), files older than a day
				+ "$now=" + System.currentTimeMillis() + "L; "
				+ "Get-ScheduledTask -TaskName 'QtJambiTest-*' -ErrorAction SilentlyContinue | Where-Object { $_.State -ne 'Running' -and $_.TaskName -match '^QtJambiTest-([0-9a-f]+)-' -and ($now - [Convert]::ToInt64($Matches[1], 16)) -gt " + STALE_TASK_AGE + " } | ForEach-Object { Unregister-ScheduledTask -TaskName $_.TaskName -Confirm:$false -ErrorAction SilentlyContinue }; "
				+ "Get-ChildItem -LiteralPath (Split-Path -Parent $started) -Filter 'task-*' -File -ErrorAction SilentlyContinue | Where-Object { $_.LastWriteTime -lt (Get-Date).AddDays(-1) } | Remove-Item -Force -ErrorAction SilentlyContinue; "
				+ PS_ALIVE
				+ "$n=" + psQuote("QtJambiTest-" + id) + "; $out=" + psQuote(out) + "; $exit=" + psQuote(exit) + "; "
				+ "$o=[Console]::OpenStandardOutput(); "
				// an interactive session of this user: explorer.exe of the user in a session other than 0; its owner
				// (computer or domain name and user name) is the account of the task ($env:USERDOMAIN is WORKGROUP under sshd)
				+ "$me=$env:USERNAME; $account=@(Get-CimInstance Win32_Process -Filter \"Name='explorer.exe'\" | Where-Object { $_.SessionId -gt 0 } | ForEach-Object { $ow=Invoke-CimMethod -InputObject $_ -MethodName GetOwner; if($ow.User -eq $me){ $ow.Domain + '\\' + $ow.User } }) | Select-Object -First 1; $interactive=[bool]$account; "
				+ "if(-not $interactive){ $p=Start-Process -FilePath 'cmd.exe' -ArgumentList ('/c \"' + " + psQuote(batch.replace('/', '\\')) + " + '\"') -NoNewWindow -PassThru -Wait; } else { "
				// without console windows: a hidden PowerShell starts the batch file hidden and waits for it (the JVM
				// inherits the hidden console; Qt's windows are shown as usual)
				+ "$hidden='Start-Process -FilePath ''cmd.exe'' -ArgumentList ''/c \"' + " + psQuote(batch.replace('/', '\\')) + " + '\"'' -WindowStyle Hidden -Wait'; "
				+ "$a=New-ScheduledTaskAction -Execute 'powershell.exe' -Argument ('-NoProfile -NonInteractive -WindowStyle Hidden -ExecutionPolicy Bypass -EncodedCommand ' + [Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes($hidden))); "
				+ "$pr=New-ScheduledTaskPrincipal -UserId $account -LogonType Interactive -RunLevel Limited; "
				+ "$st=New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit ([TimeSpan]::Zero) -MultipleInstances Parallel; "
				// the task is always unregistered (finally), also if reading the output fails (e.g. the file is locked a moment)
				+ "try { Register-ScheduledTask -TaskName $n -Action $a -Principal $pr -Settings $st -Force | Out-Null; Start-ScheduledTask -TaskName $n; "
				+ "$pos=0; $start=Get-Date; "
				+ "$tail={ try { if(Test-Path -LiteralPath $out){ $f=[IO.File]::Open($out,'Open','Read','ReadWrite'); try{ if($f.Length -gt $pos){ $f.Seek($pos,'Begin') | Out-Null; $b=New-Object byte[] ($f.Length-$pos); $r=$f.Read($b,0,$b.Length); $o.Write($b,0,$r); $o.Flush(); $script:pos+=$r } } finally { $f.Close() } } } catch { } }; "
				+ "while(-not (Test-Path -LiteralPath $exit)){ Start-Sleep -Milliseconds 500; & $tail; "
				+ "if(-not (& $alive)){ Get-CimInstance Win32_Process | Where-Object { $_.CommandLine -and $_.CommandLine.Contains(" + psQuote(id) + ") } | ForEach-Object { & taskkill.exe /T /F /PID $_.ProcessId | Out-Null }; exit 125 }; "
				+ "if(-not (Test-Path -LiteralPath $out) -and ((Get-Date)-$start).TotalSeconds -gt 60){ [Console]::Error.WriteLine('The scheduled task ' + $n + ' did not start in the interactive session'); exit 124 } }; "
				+ "Start-Sleep -Milliseconds 200; & $tail } finally { Unregister-ScheduledTask -TaskName $n -Confirm:$false -ErrorAction SilentlyContinue } }; "
				+ "if(-not $interactive){ $pos=0; $f=[IO.File]::ReadAllBytes($out); $o.Write($f,0,$f.Length); $o.Flush() }; "
				// the exit file exists before cmd has written the code into it: read it again for up to 5 seconds
				+ "$code=1; for($i=0; $i -lt 50; ++$i){ $t=$null; try{ $t=[IO.File]::ReadAllText($exit) }catch{}; $v=0; if($t -and [int]::TryParse($t.Trim(), [ref]$v)){ $code=$v; break }; Start-Sleep -Milliseconds 100 }; "
				+ "Remove-Item -LiteralPath $out,$exit,$started," + psQuote(script) + "," + psQuote(batch) + " -Force -ErrorAction SilentlyContinue; exit $code";
		List<String> result = ssh();
		result.add(target);
		String commandLine = psCommandLine(control);
		if(commandLine.length()>7000) {
			String file = base + "-control.ps1";
			writeFile(file, PS_PRELUDE + control);
			commandLine = "powershell -NoProfile -NonInteractive -InputFormat None -ExecutionPolicy Bypass -File \"" + file + "\"";
		}
		result.add(commandLineArgument(commandLine));
		return result;
	}

	private String psRemoteScript(File directory, Map<String,String> environment, List<String> command) {
		StringBuilder sb = new StringBuilder("$ErrorActionPreference='Continue'; ");
		if(directory!=null)
			sb.append("Set-Location -LiteralPath ").append(psQuote(toHostPath(directory.getAbsolutePath()))).append("; ");
		if(environment!=null) {
			for(Map.Entry<String,String> entry : environment.entrySet())
				sb.append("[Environment]::SetEnvironmentVariable(").append(psQuote(entry.getKey())).append(", ")
					.append(psQuote(toHostPath(entry.getValue()))).append("); ");
		}
		// a program given without extension (e.g. <jdk>/bin/java) is the .exe
		sb.append("$exe=").append(psQuote(toHostPath(command.get(0)))).append("; ");
		sb.append("if(-not (Test-Path -LiteralPath $exe -PathType Leaf) -and (Test-Path -LiteralPath ($exe+'.exe') -PathType Leaf)){ $exe=$exe+'.exe' }; ");
		sb.append("& $exe");
		String program = command.get(0).toLowerCase();
		if(program.endsWith(".bat") || program.endsWith(".cmd")) {
			// a batch file (e.g. ant.bat) splits unquoted arguments at ',', ';' and '=' (-Dtest=A*,B* became
			// -Dtest A* and the targets B*): the arguments in double quotes, passed verbatim (stop-parsing token,
			// valid up to the end of the line)
			sb.append(" --%");
			for(int i=1; i<command.size(); ++i)
				sb.append(' ').append(cmdQuote(toHostPath(command.get(i))));
			sb.append("\nexit $LASTEXITCODE");
		}else {
			for(int i=1; i<command.size(); ++i)
				sb.append(' ').append(psQuote(toHostPath(command.get(i))));
			sb.append("; exit $LASTEXITCODE");
		}
		return sb.toString();
	}

	/** Quotes an argument of a batch file: in double quotes if it contains blanks or characters special to cmd. */
	static String cmdQuote(String argument) {
		if(!argument.isEmpty() && !argument.matches(".*[\\s,;=&|<>^()%\"].*"))
			return argument;
		return "\"" + argument.replace("\"", "\"\"") + "\"";
	}

	/**
	 * Runs a shell command line on the host and returns its output (stdout and stderr). A failed connection
	 * (exit code 255 of ssh) is retried with growing pauses (1, 2, 4, 8, 16 s).
	 */
	String run(String commandLine, boolean failOnError) {
		List<String> command = ssh();
		command.add(target);
		command.add(commandLineArgument(commandLine));
		try {
			int exit = 0;
			String text = "";
			for(int attempt=1; attempt<=CONNECT_ATTEMPTS; ++attempt) {
				Process process = new ProcessBuilder(command).redirectErrorStream(true).start();
				process.getOutputStream().close();
				ByteArrayOutputStream out = new ByteArrayOutputStream();
				try(InputStream in = process.getInputStream()){
					byte[] buffer = new byte[8192];
					int n;
					while((n = in.read(buffer))>0)
						out.write(buffer, 0, n);
				}
				exit = process.waitFor();
				text = new String(out.toByteArray(), StandardCharsets.UTF_8);
				if(exit!=255 || attempt==CONNECT_ATTEMPTS)
					break;
				Thread.sleep(1000L << (attempt-1));
			}
			if(failOnError && exit!=0)
				throw new BuildException("ssh " + target + " '" + commandLine + "' failed (" + exit + "): " + text.trim());
			return text;
		} catch (IOException e) {
			throw new BuildException("ssh " + target + " failed: " + e.getMessage(), e);
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			throw new BuildException(e);
		}
	}

	@Override
	String javaHomeTarget(Project project) {
		String javaHome = project==null ? null : AntUtil.getPropertyAsString(PropertyHelper.getPropertyHelper(project), JAVA_HOME);
		if(javaHome!=null && !javaHome.isEmpty())
			return javaHome;
		// macOS: java_home; otherwise the JDK of javac on PATH (Windows: JAVA_HOME, else javac on PATH)
		String result = run("/usr/libexec/java_home 2>/dev/null || dirname \"$(dirname \"$(readlink -f \"$(command -v javac)\")\")\"",
				"if($env:JAVA_HOME -and (Test-Path -LiteralPath (Join-Path $env:JAVA_HOME 'bin/javac.exe'))){ $h=$env:JAVA_HOME }"
				+ "else{ $c=Get-Command javac.exe -ErrorAction SilentlyContinue; if($c){ $h=Split-Path (Split-Path $c.Source) } }; "
				+ "if($h){ [Console]::Out.Write($h.Replace('\\','/')) }", false).trim();
		String[] lines = result.split("\\r?\\n");
		result = lines[lines.length-1].trim();
		return isAbsoluteHostPath(result) ? result : null;
	}

	@Override
	String findQMake(String qmake, String qtPath, String version, String kit) {
		if(qmake!=null && !qmake.isEmpty())
			return qmake;
		List<String> candidates = new ArrayList<>();
		if(qtPath!=null && !qtPath.isEmpty()) {
			candidates.add(qtPath + "/bin/qmake");
			candidates.add(qtPath + "/" + version + "/" + kit + "/bin/qmake");
		}else {
			candidates.addAll(Arrays.asList("qmake6", "qmake-qt6", "qmake"));
		}
		StringBuilder script = new StringBuilder();
		for(String candidate : candidates) {
			if(candidate.startsWith("/"))
				script.append("[ -x ").append(quote(candidate)).append(" ] && echo ").append(quote(candidate)).append(" && exit 0; ");
			else
				script.append("command -v ").append(candidate).append(" && exit 0; ");
		}
		script.append("exit 1");
		String result = run(script.toString(), false).trim();
		return result.startsWith("/") ? result.split("\\r?\\n")[0].trim() : null;
	}

	@Override
	void mkdirs(File localDir) {
		if(workdir!=null)
			mkdirsOnHost(toHostPath(localDir.getAbsolutePath()));
	}

	/** Creates a directory and its parents on the host. */
	void mkdirsOnHost(String hostDir) {
		run("mkdir -p " + quote(hostDir), "New-Item -ItemType Directory -Force -Path " + psQuote(hostDir) + " | Out-Null", true);
	}

	/** Home directories of the hosts, determined once per JVM. */
	private static final Map<String,String> homes = new java.util.concurrent.ConcurrentHashMap<>();

	/**
	 * The working directory is &lt;base&gt;/&lt;local directory name&gt;-&lt;id&gt; ({@link CrossHost#workdirName(File)});
	 * base is workdir@&lt;spec&gt;, default the home directory of the host; ~/... and relative paths are relative to it.
	 */
	@Override
	String resolveWorkdir(String configured, File localRoot) {
		if(configured!=null)
			configured = configured.trim();
		String base;
		if(configured!=null && isAbsoluteHostPath(configured)) {
			base = configured.replace('\\', '/');
		}else {
			String home = homes.computeIfAbsent(url(), key->{
				// Windows: the user profile, with '/'
				String result = run("printf '%s' \"$HOME\"", "[Console]::Out.Write($env:USERPROFILE.Replace('\\','/'))", true).trim();
				if(!isAbsoluteHostPath(result))
					throw new BuildException("Cannot determine the home directory on " + key + ": " + result);
				return result;
			});
			if(configured==null || configured.isEmpty() || configured.equals("~"))
				base = home;
			else if(configured.startsWith("~/"))
				base = home + "/" + configured.substring(2);
			else
				base = home + "/" + configured;
		}
		return join(base, workdirName(localRoot));
	}

	@Override
	void deleteWorkdir() {
		if(workdir!=null)
			deleteOnHost(workdir);
	}

	@Override
	boolean hostFileExists(String hostPath) {
		return run("[ -e " + quote(hostPath) + " ] && echo yes",
				"if(Test-Path -LiteralPath " + psQuote(hostPath) + "){ 'yes' }", false).trim().equals("yes");
	}

	/** Deletes a file or directory on the host if it exists; failures are ignored (clean-up). */
	void deletePartial(String hostPath) {
		try {
			if(hostFileExists(hostPath))
				deleteOnHost(hostPath);
		} catch (BuildException e) {
			// clean-up only
		}
	}

	/** Whether a directory exists on the host. */
	boolean hostDirectoryExists(String hostPath) {
		return run("[ -d " + quote(hostPath) + " ] && echo yes",
				"if(Test-Path -LiteralPath " + psQuote(hostPath) + " -PathType Container){ 'yes' }", false).trim().equals("yes");
	}

	@Override
	void deleteOnHost(String hostPath) {
		if(hostPath==null || hostPath.isEmpty() || hostPath.equals("/") || hostPath.matches("^[A-Za-z]:[\\\\/]?$"))
			throw new BuildException("Refusing to delete " + hostPath + " on " + url());
		// Remove-Item -Recurse removes links themselves, not their targets
		run("rm -rf " + quote(hostPath),
				"if(Test-Path -LiteralPath " + psQuote(hostPath) + "){ Remove-Item -LiteralPath " + psQuote(hostPath) + " -Recurse -Force }", true);
	}

	@Override
	boolean isWorkdirEmpty() {
		if(workdir==null)
			return false;
		return !run("[ -d " + quote(workdir) + " ] && [ -n \"$(ls -A " + quote(workdir) + ")\" ] && echo full",
				"if((Test-Path -LiteralPath " + psQuote(workdir) + ") -and (Get-ChildItem -LiteralPath " + psQuote(workdir) + " -Force | Select-Object -First 1)){ 'full' }",
				false).trim().equals("full");
	}

	/**
	 * os.arch of a JDK on the host (e.g. aarch64, amd64), or null if it does not run. Windows on ARM also runs
	 * x64 JDKs (emulated): their os.arch is amd64.
	 */
	String javaArch(String javaHome) {
		String text = run("\"" + javaHome.replace("\"", "\\\"") + "/bin/java\" -XshowSettings:properties -version 2>&1 | grep 'os.arch'",
				"$j=Join-Path " + psQuote(javaHome) + " 'bin/java.exe'; if(Test-Path -LiteralPath $j){ $ErrorActionPreference='Continue'; "
				+ "(& $j -XshowSettings:properties -version 2>&1 | ForEach-Object { \"$_\" }) | Select-String 'os.arch' | ForEach-Object { [Console]::Out.WriteLine($_.Line) } }",
				false);
		java.util.regex.Matcher matcher = java.util.regex.Pattern.compile("os\\.arch\\s*=\\s*(\\S+)").matcher(text);
		return matcher.find() ? matcher.group(1).trim().toLowerCase() : null;
	}

	/**
	 * Ends the processes on the host whose command line contains all the given parts, e.g. an ant of an interrupted
	 * build (without a terminal, a broken ssh connection does not end the remote command: it keeps running and
	 * would interfere with the next run).
	 * @return the output (ended processes on Windows)
	 */
	String endProcesses(String... parts) {
		if(parts.length==0)
			return "";
		StringBuilder regex = new StringBuilder();
		for(String part : parts) {
			if(regex.length()>0)
				regex.append(".*");
			regex.append(part.replaceAll("([\\\\.\\[\\]{}()*+?^$|])", "\\\\$1"));
		}
		// the first character as a bracket expression: the pattern does not match the shell running pkill itself
		String pattern = regex.charAt(0)=='\\' ? regex.toString() : "[" + regex.charAt(0) + "]" + regex.substring(1);
		StringBuilder ps = new StringBuilder("$parts=@(");
		for(int i=0; i<parts.length; ++i)
			ps.append(i>0 ? "," : "").append(psQuote(parts[i]));
		ps.append("); Get-CimInstance Win32_Process | Where-Object { $c=$_.CommandLine; $_.ProcessId -ne $PID -and $c -and @($parts | Where-Object { -not $c.Contains($_) }).Count -eq 0 } | ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue; 'ended ' + $_.ProcessId }");
		return run("pkill -f " + quote(pattern) + " ; true", ps.toString(), false);
	}

	/** Content of a (small text) file on the host, or null if it does not exist. */
	String readFile(String hostPath) {
		String text = run("[ -f " + quote(hostPath) + " ] && printf '<<' && cat " + quote(hostPath),
				"if(Test-Path -LiteralPath " + psQuote(hostPath) + " -PathType Leaf){ [Console]::Out.Write('<<' + [IO.File]::ReadAllText(" + psQuote(hostPath) + ")) }",
				false);
		int idx = text.indexOf("<<");
		return idx<0 ? null : text.substring(idx+2);
	}

	@Override
	void writeFile(String hostPath, String content) {
		List<String> command = ssh();
		command.add(target);
		byte[] data = content.replace("\r\n", "\n").getBytes(StandardCharsets.UTF_8);
		boolean windows = isWindowsHost();
		String parent = null, name = hostPath;
		if(windows) {
			// as a one-file tar archive into tar.exe (PowerShell reading standard input is far too slow, see psPipe)
			int slash = Math.max(hostPath.lastIndexOf('/'), hostPath.lastIndexOf('\\'));
			parent = slash>0 ? hostPath.substring(0, slash) : ".";
			name = hostPath.substring(slash+1);
			command.add(commandLineArgument(psCommandLine("New-Item -ItemType Directory -Force -Path " + psQuote(parent) + " | Out-Null; "
					+ psPipe("tar.exe", "-x -f - -C \"" + parent + "\"", null))));
		}else {
			command.add(commandLineArgument("mkdir -p \"$(dirname " + quote(hostPath) + ")\" && cat > " + quote(hostPath)));
		}
		try {
			// a refused connection (exit code 255, or the pipe closed by ssh before the data was written, e.g. with
			// many parallel test launchers) is retried; the content is in memory
			for(int attempt=1;; ++attempt) {
				Process process = new ProcessBuilder(command).redirectErrorStream(true).start();
				IOException writeError = null;
				try(OutputStream out = process.getOutputStream()){
					if(windows) {
						TarStream.writeData(out, name, data);
						TarStream.finish(out);
					}else {
						out.write(data);
					}
				} catch (IOException e) {
					writeError = e;
				}
				drain(process);
				int exit = process.waitFor();
				if(exit==0 && writeError==null)
					return;
				if((exit==255 || writeError!=null) && attempt<CONNECT_ATTEMPTS) {
					Thread.sleep(1000L << (attempt-1));
					continue;
				}
				if(writeError!=null)
					throw writeError;
				throw new BuildException("Unable to write " + hostPath + " on " + url() + " (exit code " + exit + ")");
			}
		} catch (IOException e) {
			throw new BuildException("Unable to write " + hostPath + " on " + url() + ": " + e.getMessage(), e);
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			throw new BuildException(e);
		}
	}

	private static void drain(Process process) throws IOException {
		try(InputStream in = process.getInputStream()){
			byte[] buffer = new byte[8192];
			while(in.read(buffer)>0) {}
		}
	}

	// ------------------------------------------------------------------ synchronization

	private static File localRsync;
	private static boolean localRsyncSearched;

	/**
	 * rsync found in PATH, or null. On Windows rsync ports expect their own path notation (e.g. /cygdrive),
	 * so the Java synchronization is used there.
	 */
	private static synchronized File localRsync() {
		if(!localRsyncSearched) {
			localRsyncSearched = true;
			String path = System.getenv("PATH");
			if(!WINDOWS && path!=null) {
				for(String dir : path.split(File.pathSeparator)) {
					File file = new File(dir, "rsync");
					if(!dir.isEmpty() && file.isFile()) {
						localRsync = file.getAbsoluteFile();
						break;
					}
				}
			}
		}
		return localRsync;
	}

	/** File name pattern (* and ?) as regular expression. */
	private static java.util.regex.Pattern glob(String pattern) {
		StringBuilder regex = new StringBuilder();
		for(char c : pattern.toCharArray()) {
			switch(c) {
			case '*': regex.append("[^/]*"); break;
			case '?': regex.append("[^/]"); break;
			default: regex.append(java.util.regex.Pattern.quote(String.valueOf(c)));
			}
		}
		return java.util.regex.Pattern.compile(regex.toString());
	}

	/** File filter: includes (file names; empty: all) and excludes (any path element). */
	private static final class Filter {
		final List<java.util.regex.Pattern> includes = new ArrayList<>();
		final List<java.util.regex.Pattern> excludes = new ArrayList<>();
		Filter(List<String> includes, List<String> excludes) {
			if(includes!=null)
				for(String pattern : includes)
					this.includes.add(glob(pattern));
			if(excludes!=null)
				for(String pattern : excludes)
					this.excludes.add(glob(pattern.endsWith("/") ? pattern.substring(0, pattern.length()-1) : pattern));
		}
		boolean excluded(String path) {
			for(String element : path.split("/")) {
				for(java.util.regex.Pattern pattern : excludes) {
					if(pattern.matcher(element).matches())
						return true;
				}
			}
			return false;
		}
		boolean accepts(String path) {
			if(excluded(path))
				return false;
			if(includes.isEmpty())
				return true;
			String name = path.substring(path.lastIndexOf('/')+1);
			for(java.util.regex.Pattern pattern : includes) {
				if(pattern.matcher(name).matches())
					return true;
			}
			return false;
		}
	}

	/** Modification time (seconds) and size of a file, with its path as stored (host file systems may use NFD). */
	private static final class Stamp {
		final long mtime, size;
		final String name;
		Stamp(long mtime, long size, String name) { this.mtime = mtime; this.size = size; this.name = name; }
		boolean same(Stamp other) { return other!=null && other.mtime==mtime && other.size==size; }
	}

	/** Paths are compared in Unicode NFC: macOS stores names decomposed (NFD), Windows composed. */
	private static String normalize(String path) {
		return java.text.Normalizer.normalize(path, java.text.Normalizer.Form.NFC);
	}

	/**
	 * Marker of a tar push in progress, first entry of the archive with the NUL separated paths of the transfer
	 * and last entry again empty. libarchive (bsdtar of macOS, tar.exe of Windows) completes a file of a truncated
	 * archive with zeros to its declared size and sets its modification time, so an interrupted transfer leaves
	 * files with the local stamp; the paths in a non-empty marker are transferred again.
	 */
	static final String PENDING = ".qtjambi-pending";

	/**
	 * Regular files below a host directory (relative paths) with their stamps; empty if the directory is missing.
	 * Files of an interrupted push (see {@link #PENDING}) get an invalid stamp; the marker itself is not listed.
	 */
	private Map<String,Stamp> listHost(String hostDir) {
		// GNU stat (-c) or BSD stat (-f); then the paths of the marker as "P <path>"
		String script = "cd " + quote(hostDir) + " 2>/dev/null || exit 0; "
				+ "{ find . -type f -print0 | xargs -0 stat -c '%Y %s %n' 2>/dev/null || find . -type f -print0 | xargs -0 stat -f '%m %z %N'; }; "
				+ "if [ -s " + PENDING + " ]; then tr '\\000' '\\n' < " + PENDING + " | sed 's/^/P /'; fi";
		// Windows: the same lines (seconds since 1970, size, ./relative path with '/')
		String psScript = "$d=" + psQuote(hostDir) + "; if(-not (Test-Path -LiteralPath $d -PathType Container)){ exit 0 }; "
				+ "$root=(Resolve-Path -LiteralPath $d).ProviderPath.TrimEnd('\\')+'\\'; "
				+ "$e=[DateTime]::new(1970,1,1,0,0,0,[DateTimeKind]::Utc); "
				+ "Get-ChildItem -LiteralPath $d -Recurse -File -Force | ForEach-Object { "
				+ "[Console]::Out.WriteLine([string][long][Math]::Floor(($_.LastWriteTimeUtc-$e).TotalSeconds) + ' ' + $_.Length + ' ./' "
				+ "+ $_.FullName.Substring($root.Length).Replace('\\','/')) }; "
				+ "$p=Join-Path $root '" + PENDING + "'; if(Test-Path -LiteralPath $p){ "
				+ "[IO.File]::ReadAllText($p).Split([char]0) | Where-Object { $_ } | ForEach-Object { [Console]::Out.WriteLine('P ' + $_) } }";
		Map<String,Stamp> result = new java.util.TreeMap<>();
		List<String> pending = new ArrayList<>();
		for(String line : run(script, psScript, true).split("\\r?\\n")) {
			if(line.startsWith("P ")) {
				pending.add(line.substring(2));
				continue;
			}
			String[] parts = line.split(" ", 3);
			if(parts.length==3 && parts[2].startsWith("./")) {
				try {
					String name = parts[2].substring(2);
					if(!name.equals(PENDING))
						result.put(normalize(name), new Stamp(Long.parseLong(parts[0]), Long.parseLong(parts[1]), name));
				} catch (NumberFormatException e) {
				}
			}
		}
		// possibly incomplete: never equal to a local stamp
		for(String name : pending) {
			Stamp stamp = result.get(normalize(name));
			if(stamp!=null)
				result.put(normalize(name), new Stamp(-1, -1, stamp.name));
		}
		return result;
	}

	/** Regular files below a local directory (relative '/' paths) accepted by the filter. */
	private static Map<String,Stamp> listLocal(File dir, Filter filter) {
		Map<String,Stamp> result = new java.util.TreeMap<>();
		if(!dir.isDirectory())
			return result;
		java.nio.file.Path root = dir.toPath();
		try(java.util.stream.Stream<java.nio.file.Path> paths = java.nio.file.Files.walk(root)){
			for(java.nio.file.Path path : (Iterable<java.nio.file.Path>)paths::iterator) {
				if(!java.nio.file.Files.isRegularFile(path))
					continue;
				String relative = root.relativize(path).toString().replace('\\', '/');
				if(filter.accepts(relative)) {
					File file = path.toFile();
					result.put(normalize(relative), new Stamp(file.lastModified()/1000, file.length(), relative));
				}
			}
		} catch (IOException e) {
			throw new BuildException("Unable to list " + dir + ": " + e.getMessage(), e);
		}
		return result;
	}

	/**
	 * Deletes the files named (NUL separated paths) below a host directory. Windows: the list is written to a file
	 * first (standard input into PowerShell is far too slow, see psPipe).
	 */
	private void deleteListed(String hostDir, String names) throws IOException, InterruptedException {
		if(isWindowsHost()) {
			String listFile = hostDir + "/.qtjambi-delete-" + Long.toHexString(System.nanoTime());
			writeFile(listFile, names);
			run(psCommandLine(psDeleteListed(hostDir, listFile)), false);
			return;
		}
		Process process = start("cd " + quote(hostDir) + " && xargs -0 rm -f --");
		try(OutputStream out = process.getOutputStream()){
			out.write(names.getBytes(StandardCharsets.UTF_8));
		}
		drain(process);
		process.waitFor();
	}

	/** Starts a remote shell command line with stdin and stdout connected. */
	private Process start(String commandLine) throws IOException {
		List<String> command = ssh();
		command.add(target);
		command.add(commandLineArgument(commandLine));
		return new ProcessBuilder(command).redirectError(ProcessBuilder.Redirect.INHERIT).start();
	}

	/**
	 * Transfers changed files between a local and a host directory.
	 * @param push true: local -&gt; host (with delete: also removes host files missing locally, except excluded ones)
	 */
	private void sync(Project project, File localDir, String hostDir, boolean push, boolean delete, List<String> includes, List<String> excludes) {
		// a broken connection (e.g. the host briefly unreachable on WLAN) is retried after a pause: the next attempt
		// lists the host again and only transfers what is still missing (half-written files are deleted or pending)
		for(int attempt=1;; ++attempt) {
			try {
				syncOnce(project, localDir, hostDir, push, delete, includes, excludes);
				return;
			} catch (BuildException e) {
				if(attempt>=SYNC_ATTEMPTS || Thread.currentThread().isInterrupted())
					throw e;
				long pause = 15L << (attempt-1); // 15, 30, 60 s
				if(project!=null)
					project.log("Synchronizing with " + url() + " failed (" + e.getMessage() + "), attempt " + (attempt+1) + " of " + SYNC_ATTEMPTS + " in " + pause + " s", Project.MSG_WARN);
				try {
					Thread.sleep(pause*1000);
				} catch (InterruptedException ie) {
					Thread.currentThread().interrupt();
					throw e;
				}
			}
		}
	}

	/** Attempts of a synchronization (see {@link #sync}). */
	private static final int SYNC_ATTEMPTS = 4;

	private void syncOnce(Project project, File localDir, String hostDir, boolean push, boolean delete, List<String> includes, List<String> excludes) {
		if(project!=null)
			project.log("Synchronizing " + (push ? localDir + " -> " + url() + ":" + hostDir : url() + ":" + hostDir + " -> " + localDir), Project.MSG_INFO);
		File rsync = localRsync();
		if(rsync!=null && !isWindowsHost()) {
			rsync(project, rsync, localDir, hostDir, push, delete, includes, excludes);
			return;
		}
		Filter filter = new Filter(includes, excludes);
		Map<String,Stamp> host;
		try(SyncProgress progress = new SyncProgress(project, "listing " + url() + ":" + hostDir, -1, -1)){
			progress.status("waiting for the file list of the host");
			host = listHost(hostDir);
		}
		try {
			if(push) {
				Map<String,Stamp> local = listLocal(localDir, filter);
				List<String> changed = new ArrayList<>();
				long changedBytes = 0;
				for(Map.Entry<String,Stamp> entry : local.entrySet()) {
					if(!entry.getValue().same(host.get(entry.getKey()))) {
						changed.add(entry.getValue().name);
						changedBytes += entry.getValue().size;
					}
				}
				if(!changed.isEmpty()) {
					if(project!=null)
						project.log("  " + changed.size() + " of " + local.size() + " files changed (" + changedBytes/(1024*1024) + " MB)", Project.MSG_INFO);
					Process process = isWindowsHost()
							// first ends a tar of an earlier, broken push into this directory (still writing there)
							? start(psCommandLine("Get-CimInstance Win32_Process -Filter \"Name='tar.exe'\" | Where-Object { $_.CommandLine -and $_.CommandLine.Contains("
									+ psQuote("-C \"" + hostDir + "\"") + ") } | ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }; "
									+ "New-Item -ItemType Directory -Force -Path " + psQuote(hostDir) + " | Out-Null; "
									+ psPipe("tar.exe", "-x -f - -C \"" + hostDir + "\"", null)))
							: start("mkdir -p " + quote(hostDir) + " && tar -x -f - -C " + quote(hostDir));
					try {
						try(SyncProgress progress = new SyncProgress(project, "push", changed.size(), changedBytes);
								OutputStream out = new java.io.BufferedOutputStream(progress.wrap(process.getOutputStream()), 1<<16)){
							// marker with the paths first, emptied as last entry (see PENDING)
							// also still pending files outside this transfer (another filter on the same directory)
							StringBuilder pending = new StringBuilder();
							for(String path : changed)
								pending.append(path).append('\0');
							for(Map.Entry<String,Stamp> entry : host.entrySet()) {
								if(entry.getValue().mtime==-1 && !local.containsKey(entry.getKey()))
									pending.append(entry.getValue().name).append('\0');
							}
							TarStream.writeData(out, PENDING, pending.toString().getBytes(StandardCharsets.UTF_8));
							for(String path : changed) {
								progress.file(path);
								TarStream.writeFile(out, path, new File(localDir, path.replace('/', File.separatorChar)));
							}
							TarStream.writeData(out, PENDING, new byte[0]);
							TarStream.finish(out);
						}
						drain(process);
						if(process.waitFor()!=0)
							throw new BuildException("Transfer to " + url() + ":" + hostDir + " failed");
					} catch (IOException | BuildException | InterruptedException e) {
						process.destroy();
						deletePartialPush(project, hostDir, changed, local);
						throw e;
					}
				}
				int deleted = 0;
				if(delete) {
					StringBuilder names = new StringBuilder();
					for(Map.Entry<String,Stamp> entry : host.entrySet()) {
						if(!local.containsKey(entry.getKey()) && !filter.excluded(entry.getKey())) {
							names.append(entry.getValue().name).append('\0');
							++deleted;
						}
					}
					if(deleted>0)
						deleteListed(hostDir, names.toString());
				}
				if(project!=null)
					project.log("  " + changed.size() + " of " + local.size() + " files transferred, " + deleted + " removed", Project.MSG_VERBOSE);
			}else {
				List<String> changed = new ArrayList<>();
				long changedBytes = 0;
				for(Map.Entry<String,Stamp> entry : host.entrySet()) {
					if(!filter.accepts(entry.getKey()))
						continue;
					File file = new File(localDir, entry.getKey().replace('/', File.separatorChar));
					Stamp local = file.isFile() ? new Stamp(file.lastModified()/1000, file.length(), entry.getKey()) : null;
					if(!entry.getValue().same(local)) {
						changed.add(entry.getValue().name);
						changedBytes += entry.getValue().size;
					}
				}
				if(!changed.isEmpty()) {
					if(project!=null)
						project.log("  " + changed.size() + " files changed (" + changedBytes/(1024*1024) + " MB)", Project.MSG_INFO);
					StringBuilder names = new StringBuilder();
					for(String path : changed)
						names.append(path).append('\0');
					// Windows host: the file list as a file there; tar.exe reading it from standard input does not get
					// the end of input there (seen with a list of 80 KB: tar waited forever after reading all of it)
					String listFile = null;
					if(isWindowsHost()) {
						listFile = (workdir!=null ? workdir + "/.qtjambi" : hostDir) + "/pull-" + Long.toHexString(System.nanoTime()) + ".lst";
						writeFile(listFile, names.toString());
					}
					Process process = listFile!=null
							? start(psCommandLine(psPipe("tar.exe", "--null -c -f - -T \"" + listFile + "\"", hostDir)))
							: start("cd " + quote(hostDir) + " && tar --null -c -f - -T -");
					final boolean listOnStdin = listFile==null;
					// write the file list while reading the archive
					Thread writer = new Thread(()->{
						try(OutputStream out = process.getOutputStream()){
							if(listOnStdin)
								out.write(names.toString().getBytes(StandardCharsets.UTF_8));
						} catch (IOException e) {
						}
					});
					writer.start();
					java.nio.file.Path root = localDir.getAbsoluteFile().toPath().normalize();
					try(SyncProgress progress = new SyncProgress(project, "pull", changed.size(), changedBytes);
							InputStream in = new java.io.BufferedInputStream(progress.wrap(process.getInputStream()), 1<<16)){
						TarStream.extract(in, path->{
							progress.file(path);
							java.nio.file.Path target = root.resolve(normalize(path)).normalize();
							return target.startsWith(root) ? target.toFile() : null;
						});
					}
					writer.join();
					int exit = process.waitFor();
					if(listFile!=null)
						run(psCommandLine("Remove-Item -LiteralPath " + psQuote(listFile) + " -Force -ErrorAction SilentlyContinue"), false);
					if(exit!=0)
						throw new BuildException("Transfer from " + url() + ":" + hostDir + " failed");
				}
				if(project!=null)
					project.log("  " + changed.size() + " files transferred", Project.MSG_VERBOSE);
			}
		} catch (IOException e) {
			throw new BuildException("Synchronizing with " + url() + " failed: " + e.getMessage(), e);
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			throw new BuildException(e);
		}
	}

	/**
	 * After a failed transfer: deletes the files of the transfer that do not match their local stamp on the host.
	 * tar sets a file's modification time when the file is complete, so a half-written file always differs; files
	 * not transferred yet keep differing as before. The next synchronization transfers them again.
	 */
	private void deletePartialPush(Project project, String hostDir, List<String> changed, Map<String,Stamp> local) {
		try {
			Map<String,Stamp> host = listHost(hostDir);
			StringBuilder names = new StringBuilder();
			int count = 0;
			for(String path : changed) {
				String key = normalize(path);
				Stamp hostStamp = host.get(key);
				Stamp localStamp = local.get(key);
				if(hostStamp!=null && (localStamp==null || !localStamp.same(hostStamp))) {
					names.append(hostStamp.name).append('\0');
					++count;
				}
			}
			if(count>0) {
				deleteListed(hostDir, names.toString());
				if(project!=null)
					project.log("  " + count + " incompletely transferred files deleted on " + url(), Project.MSG_INFO);
			}
		} catch (Exception e) {
			if(project!=null)
				project.log("  unable to delete incompletely transferred files on " + url() + ": " + e.getMessage(), Project.MSG_WARN);
			if(e instanceof InterruptedException)
				Thread.currentThread().interrupt();
		}
	}

	/** Synchronization with rsync found in PATH. */
	private void rsync(Project project, File rsync, File localDir, String hostDir, boolean push, boolean delete, List<String> includes, List<String> excludes) {
		List<String> command = new ArrayList<>(Arrays.asList(rsync.getAbsolutePath(), "-a", "-e", String.join(" ", ssh())));
		if(delete)
			command.add("--delete");
		if(rsyncHasProgress(rsync))
			command.addAll(SyncProgress.RSYNC_PROGRESS);
		if(excludes!=null)
			for(String exclude : excludes)
				command.add("--exclude=" + exclude);
		if(includes!=null && !includes.isEmpty()) {
			command.addAll(Arrays.asList("--prune-empty-dirs", "--include=*/"));
			for(String include : includes)
				command.add("--include=" + include);
			command.add("--exclude=*");
		}
		if(push) {
			run("mkdir -p " + quote(hostDir), true);
			command.add(localDir.getAbsolutePath() + "/");
			command.add(target + ":" + hostDir + "/");
		}else {
			localDir.mkdirs();
			command.add(target + ":" + hostDir + "/");
			command.add(localDir.getAbsolutePath() + "/");
		}
		try {
			SyncProgress.runRsync(project, push ? "push" : "pull", command);
		} catch (IOException e) {
			throw new BuildException("rsync " + (push ? "to " : "from ") + url() + " failed: " + e.getMessage(), e);
		}
	}

	private static Boolean rsyncProgress;

	/** Whether the local rsync knows --info=progress2 (rsync 3.1 or later; not openrsync or rsync 2.x of macOS). */
	private static synchronized boolean rsyncHasProgress(File rsync) {
		if(rsyncProgress==null) {
			rsyncProgress = false;
			try {
				Process process = new ProcessBuilder(rsync.getAbsolutePath(), "--version").redirectErrorStream(true).start();
				String text = new String(readAll(process.getInputStream()), StandardCharsets.UTF_8);
				process.waitFor();
				java.util.regex.Matcher m = java.util.regex.Pattern.compile("rsync\\s+version\\s+v?(\\d+)\\.(\\d+)").matcher(text);
				if(m.find() && !text.contains("openrsync")) {
					int major = Integer.parseInt(m.group(1)), minor = Integer.parseInt(m.group(2));
					rsyncProgress = major>3 || (major==3 && minor>=1);
				}
			} catch (IOException e) {
			} catch (InterruptedException e) {
				Thread.currentThread().interrupt();
			}
		}
		return rsyncProgress;
	}

	private static byte[] readAll(InputStream in) throws IOException {
		ByteArrayOutputStream out = new ByteArrayOutputStream();
		byte[] buffer = new byte[8192];
		int n;
		while((n = in.read(buffer))>0)
			out.write(buffer, 0, n);
		in.close();
		return out.toByteArray();
	}

	@Override
	void push(Project project, File localDir, List<String> excludes) {
		if(workdir==null || !localDir.isDirectory())
			return;
		sync(project, localDir, toHostPath(localDir.getAbsolutePath()), true, true, null, excludes);
	}

	@Override
	void pull(Project project, File localDir, List<String> excludes) {
		if(workdir==null)
			return;
		sync(project, localDir, toHostPath(localDir.getAbsolutePath()), false, false, null, excludes);
	}

	/** Copies the files of a host directory whose names match the include patterns back. */
	void pullFiltered(Project project, File localDir, List<String> includes) {
		sync(project, localDir, toHostPath(localDir.getAbsolutePath()), false, false, includes, null);
	}

	/** Copies the changed files of a local directory whose names match the include patterns to a host directory. */
	void pushFiltered(Project project, File localDir, String hostDir, List<String> includes) {
		sync(project, localDir, hostDir, true, false, includes, null);
	}

	/**
	 * Pushes the Java jars of a distribute directory (changed files only, nothing deleted): not the native,
	 * debuginfo, sources and javadoc jars, which stay as the host built them.
	 */
	void pushJars(Project project, File distribute) {
		sync(project, distribute, toHostPath(distribute.getAbsolutePath()), true, false, Arrays.asList("*.jar"),
				Arrays.asList("native", "debuginfo", "sources", "javadocs"));
	}

	/** Marker written into a host directory after a complete {@link #pushComplete} transfer. */
	static final String TRANSFER_COMPLETE = ".qtjambi-transfer-complete";

	/**
	 * Mirrors a local directory to a host directory unless it was transferred there completely before (force:
	 * always). Completeness is recorded by a marker file written after the transfer, so that an interrupted transfer
	 * (its half-written files are deleted, files not transferred yet are missing) is continued by the next run.
	 */
	void pushComplete(Project project, File localDir, String hostDir, boolean force) {
		String marker = hostDir + "/" + TRANSFER_COMPLETE;
		if(!force && hostFileExists(marker))
			return;
		if(hostFileExists(marker))
			deleteOnHost(marker);
		pushTo(project, localDir, hostDir, java.util.Collections.singletonList(TRANSFER_COMPLETE));
		writeFile(marker, localDir.getAbsolutePath() + "\n");
	}

	/**
	 * Windows host: ends Java processes still running from this working directory, e.g. a hung test JVM of an
	 * earlier ant run in the interactive session, which survived the JUnit timeout of its launcher here. Their open
	 * jars cannot be replaced, so the next push of the test inputs would fail. POSIX hosts replace open files.
	 * @return a report of the ended processes and of those that could not be ended (with the reason), or null if
	 *         there were none
	 */
	String stopStaleJavaProcesses() {
		if(workdir==null || !isWindowsHost())
			return null;
		String dir = workdir.replace('\\', '/');
		// a process still existing after Stop-Process (e.g. stuck in a driver call) counts as not ended
		String output = run(psCommandLine("$w=" + psQuote(dir) + "; $ids=@(); "
				+ "Get-CimInstance Win32_Process -Filter \"Name='java.exe' OR Name='javaw.exe'\" -ErrorAction SilentlyContinue | "
				+ "Where-Object { $_.CommandLine -and $_.CommandLine.Replace('\\','/').IndexOf($w, [StringComparison]::OrdinalIgnoreCase) -ge 0 } | "
				+ "ForEach-Object { $id=$_.ProcessId; $ids+=$id; try { Stop-Process -Id $id -Force -ErrorAction Stop } catch { \"failed=$id \" + $_.Exception.Message } }; "
				+ "$alive=@(); if($ids.Count -gt 0){ Start-Sleep -Seconds 3; $alive=@(Get-Process -Id $ids -ErrorAction SilentlyContinue | ForEach-Object { $_.Id }) }; "
				+ "\"ended=\" + ($ids.Count-$alive.Count) + \" alive=\" + ($alive -join ',')"), false);
		if(output==null)
			return null;
		java.util.regex.Matcher matcher = java.util.regex.Pattern.compile("ended=(\\d+) alive=([\\d,]*)").matcher(output);
		if(!matcher.find())
			return null;
		int ended = Integer.parseInt(matcher.group(1));
		String alive = matcher.group(2);
		if(ended==0 && alive.isEmpty())
			return null;
		StringBuilder report = new StringBuilder();
		if(ended>0)
			report.append("ended ").append(ended).append(" Java process(es) of an earlier run on ").append(url());
		if(!alive.isEmpty()) {
			if(report.length()>0)
				report.append("; ");
			report.append("unable to end Java process(es) ").append(alive).append(" of an earlier run on ").append(url())
				.append(" (their jars stay locked, end them on the host or restart it)");
			java.util.regex.Matcher failed = java.util.regex.Pattern.compile("failed=(\\d+) ([^\\r\\n]*)").matcher(output);
			while(failed.find())
				report.append("\n  ").append(failed.group(1)).append(": ").append(failed.group(2).trim());
		}
		return report.toString();
	}

	/** Mirrors a local directory to an arbitrary host directory. */
	void pushTo(Project project, File localDir, String hostDir, List<String> excludes) {
		sync(project, localDir, hostDir, true, true, null, excludes);
	}

	/** Operating system and machine of the host (uname -s, uname -m), determined once per JVM. */
	private static final Map<String,String[]> unames = new java.util.concurrent.ConcurrentHashMap<>();

	private String[] uname() {
		return unames.computeIfAbsent(url(), key->{
			// Windows: "Windows" and PROCESSOR_ARCHITECTURE (AMD64, ARM64)
			String[] lines = run("uname -s; uname -m",
					"[Console]::Out.WriteLine('Windows'); [Console]::Out.WriteLine($env:PROCESSOR_ARCHITECTURE)", true).trim().split("\\r?\\n");
			return new String[] {lines.length>0 ? lines[0].trim() : "", lines.length>1 ? lines[1].trim() : ""};
		});
	}

	/**
	 * JDKs on the host: downloaded here for the host's operating system (uname -s: Darwin -&gt; mac, otherwise linux)
	 * and architecture (of the configuration, otherwise uname -m), copied into the working directory of the host
	 * (<code>&lt;workdir&gt;/resources/jdk/&lt;os&gt;-&lt;arch&gt;/&lt;release&gt;</code>) and extracted there by tar into
	 * &lt;release&gt;.part, which is renamed when complete (macOS archives: their Contents/Home). A failed transfer
	 * or extraction leaves nothing behind on the host.
	 */
	@Override
	JdkProvider.Target jdkTarget(String spec) {
		final Ssh host = this;
		return new JdkProvider.Target() {
			@Override public String os() {
				String system = uname()[0];
				return system.equalsIgnoreCase("Darwin") ? "mac" : system.equalsIgnoreCase("Windows") ? "windows" : "linux";
			}
			@Override public String arch() {
				// the configuration determines it for linux-x64/-arm64 (e.g. an arm64 JDK in a sysroot);
				// macos (universal builds) and others: the host's machine
				if(spec!=null && (spec.endsWith("-x64") || spec.endsWith("-arm64")) && !spec.startsWith("android"))
					return JdkProvider.arch(spec);
				String machine = uname()[1];
				return machine.equalsIgnoreCase("arm64") || machine.equalsIgnoreCase("aarch64") ? "aarch64" : "x64";
			}
			@Override public boolean isDirectory(String path) { return host.hostDirectoryExists(path); }
			@Override public String targetPath(File localDir) { return toHostPath(localDir.getAbsolutePath()); }
			@Override public String describe() { return url() + " " + os() + "-" + arch(); }
			@Override public void extract(Project project, File archive, File dir) throws IOException {
				if(workdir==null)
					throw new IOException("Providing JDKs on " + url() + " needs its working directory (workdir/test.workdir)");
				String hostDir = toHostPath(dir.getAbsolutePath());
				String hostParent = toHostPath(dir.getParentFile().getAbsolutePath());
				if(hostDir.equals(dir.getAbsolutePath()) || !isAbsoluteHostPath(hostDir))
					throw new IOException(dir + " is outside of " + localRoot + ": not available on " + url());
				String part = hostDir + ".part";
				String hostArchive = hostParent + "/" + archive.getName();
				boolean windows = isWindowsHost();
				boolean done = false;
				try {
					if(windows) {
						host.deletePartial(part);
						host.mkdirsOnHost(part);
					}else {
						host.run("rm -rf " + quote(part) + " && mkdir -p " + quote(part), true);
					}
					// only the archive, not the other JDKs of the directory
					host.pushFiltered(project, archive.getParentFile(), hostParent, java.util.Collections.singletonList(archive.getName()));
					// tar -v lists each extracted file: progress reports; macOS: the JDK home is <top>/Contents/Home
					List<String> extractCommand = ssh();
					extractCommand.add(target);
					if(windows) {
						// tar.exe of Windows (bsdtar) also extracts the zip archives of Windows JDKs; it lists to stderr
						extractCommand.add(commandLineArgument(psCommandLine(
								"$psi=New-Object Diagnostics.ProcessStartInfo 'tar.exe'; "
								+ "$psi.Arguments=" + psQuote("-xvf \"" + hostArchive + "\" --strip-components=1 -C \"" + part + "\"") + "; "
								+ "$psi.UseShellExecute=$false; $psi.RedirectStandardError=$true; $psi.RedirectStandardOutput=$true; "
								+ "$t=[Diagnostics.Process]::Start($psi); "
								+ "while(($l=$t.StandardError.ReadLine()) -ne $null){ [Console]::Out.WriteLine($l) }; "
								+ "$t.StandardOutput.ReadToEnd() | Out-Null; $t.WaitForExit(); if($t.ExitCode -ne 0){ exit $t.ExitCode }; "
								+ "if(Test-Path -LiteralPath " + psQuote(hostDir) + "){ Remove-Item -LiteralPath " + psQuote(hostDir) + " -Recurse -Force }; "
								+ "Move-Item -LiteralPath " + psQuote(part) + " -Destination " + psQuote(hostDir))));
					}else {
						extractCommand.add(commandLineArgument("tar -xzvf " + quote(hostArchive) + " --strip-components=1 -C " + quote(part)
								+ " && rm -rf " + quote(hostDir)
								+ " && if [ -d " + quote(part + "/Contents/Home") + " ]; then mv " + quote(part + "/Contents/Home") + " " + quote(hostDir) + " && rm -rf " + quote(part)
								+ "; else mv " + quote(part) + " " + quote(hostDir) + "; fi"));
					}
					SyncProgress.runCountingLines(project, "extract " + archive.getName() + " on " + url(), extractCommand);
					done = true;
				} catch (BuildException e) {
					throw new IOException(e.getMessage(), e);
				} finally {
					// the archive always, the partial JDK after a failure
					if(windows) {
						host.deletePartial(hostArchive);
						if(!done)
							host.deletePartial(part);
					}else {
						host.run("rm -f " + quote(hostArchive) + (done ? "" : "; rm -rf " + quote(part)), false);
					}
				}
			}
		};
	}
}
