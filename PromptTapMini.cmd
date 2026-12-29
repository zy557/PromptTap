@echo off
chcp 65001 >nul
cd /d "%~dp0" || exit /b
set "z=%~f0"
md prompts 2>nul
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -STA -Command "$ErrorActionPreference='Stop';$g=Get-Content prompttap.ini -ErrorAction SilentlyContinue;$c=if($g -contains 'language=en' -or ($g -notcontains 'language=zh' -and $PSUICulture -notlike 'zh*')){'Prompt','+ Save clipboard','Copy raw text'}else{'提示词','＋ 收藏剪贴板','复制原文'};$h=$c[0];$f=@(dir prompts\*.txt -File|sort LastWriteTime -Descending);$i=0;$r=@($c[1],'Ctrl+Alt+J';$f|foreach{[IO.File]::ReadAllText($_.FullName) -creplace '^#!PT1\t(-|P?T|P)\t.*?\t.*?\r?\n'})|foreach{[pscustomobject]@{ID=$i;$h=$_};$i++}|Out-GridView -Title ('PromptTap · '+$c[2]) -OutputMode Single;if(!$r){exit};$n=$r.ID;if(!$n){$t=Get-Clipboard -Raw;if($t -and $t.Trim()){[IO.File]::WriteAllText((pwd).Path+'\prompts\'+[guid]::NewGuid()+'.txt',$t)}}elseif($n -eq 1){$w=New-Object -ComObject WScript.Shell;$p=$w.SpecialFolders('Desktop')+'\PromptTapMini.lnk';if(!(Test-Path -LiteralPath $p)){$l=$w.CreateShortcut($p);$l.TargetPath=$env:z;$l.Hotkey='CTRL+ALT+J';$l.WindowStyle=7;$l.Save()}}else{Set-Clipboard -Value $r.$h;$f[$n-2].LastWriteTime=Get-Date}"
