/*
 * This file is part of nzbget. See <https://nzbget.com>.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */


/*
 * Windows (dialogs), menus, tabs and parts that fold in. They used to come from the scripts of Bootstrap 2, which
 * nobody maintains any more. The names are the same, so the rest of the web-interface did not have to change:
 *
 *   $(window).modal()                    opens it, a click beside it or Escape closes it
 *   $(window).modal({backdrop: 'static'})  a click beside it does nothing
 *   $(window).modal('hide')              closes it
 *   $(link).tab('show')                  shows the page that the link points to
 *
 *   data-toggle="modal"     in a button or link: opens the window in href or data-target
 *   data-dismiss="modal"    in a window: closes it
 *   data-toggle="dropdown"  opens the menu next to the button, by the class "open" of the parent
 *   data-toggle="tab"       shows the page in href
 *   data-toggle="collapse"  unfolds the part in href and folds in the others in data-parent
 *
 * Events: "show" before (can be prevented for a tab), "shown" after, for windows also "hide" and "hidden".
 */

(function($)
{
	'use strict';

	// The element that a button or link is for, e.g. href="#AddDialog". "#" alone is none.
	function targetOf(element)
	{
		var id = element.getAttribute('data-target') || element.getAttribute('href') || '';
		return id.length > 1 && id[0] === '#' ? document.getElementById(id.substring(1)) : null;
	}


	/*** WINDOWS ********************************************************/

	// The open ones, the last one is on top: {element, options, backdrop}
	var openWindows = [];

	function findWindow(element)
	{
		return openWindows.findIndex(function(win) { return win.element === element; });
	}

	function openWindow(element, options)
	{
		if (findWindow(element) > -1)
		{
			return;
		}

		$(element).trigger('show');

		var win = { element: element, options: options, backdrop: document.createElement('div') };
		openWindows.push(win);

		// The dark area behind all windows. To cover a window that is already open it needs the class "modal-2".
		win.backdrop.className = 'modal-backdrop in';
		win.backdrop.addEventListener('click', function()
		{
			if (options.backdrop !== 'static')
			{
				closeWindow(element);
			}
		});
		document.body.appendChild(win.backdrop);
		document.body.classList.add('modal-open');

		$(element).show().addClass('in').trigger('shown');
	}

	function closeWindow(element)
	{
		var index = findWindow(element);
		if (index === -1)
		{
			return;
		}

		$(element).trigger('hide');

		var win = openWindows.splice(index, 1)[0];
		document.body.classList.toggle('modal-open', openWindows.length > 0);
		$(element).removeClass('in').hide();

		// After the window but before "hidden", because its functions may open the next window.
		win.backdrop.remove();
		$(element).trigger('hidden');
	}

	$.fn.modal = function(option)
	{
		return this.each(function()
		{
			if (option === 'hide')
			{
				closeWindow(this);
			}
			else
			{
				openWindow(this, option || {});
			}
		});
	};

	$(document).on('keyup', function(e)
	{
		// Only the one on top. The others stay open.
		if (e.key === 'Escape' && openWindows.length > 0)
		{
			closeWindow(openWindows[openWindows.length - 1].element);
		}
	});


	/*** MENUS **********************************************************/

	function closeMenus()
	{
		$('[data-toggle="dropdown"]').parent().removeClass('open');
	}

	function toggleMenu(e)
	{
		if (!$(this).is('.disabled, :disabled'))
		{
			var parent = $(this).parent();
			var wasOpen = parent.hasClass('open');
			closeMenus();
			parent.toggleClass('open', !wasOpen);
		}
		// Not further to the page, because a click there closes all menus.
		return false;
	}


	/*** TABS ***********************************************************/

	function showTab(link)
	{
		var item = $(link).parent('li');
		if (item.hasClass('active'))
		{
			return;
		}

		var event = $.Event('show');
		$(link).trigger(event);
		if (event.isDefaultPrevented())
		{
			return;
		}

		item.addClass('active').siblings().removeClass('active');

		var page = $(targetOf(link));
		page.siblings('.active').removeClass('active in');
		page.addClass('active');
		if (page.length)
		{
			page[0].offsetWidth; // draws it once without "in", otherwise it is not faded in
		}
		page.addClass('in');

		$(link).trigger('shown');
	}

	$.fn.tab = function()
	{
		return this.each(function() { showTab(this); });
	};


	/*** PARTS THAT FOLD IN *********************************************/

	// The style sheet animates the height, but only from one number to another. "in" stands for the full height.
	function fold(part, open)
	{
		part.style.height = part.scrollHeight + 'px';
		if (open)
		{
			part.addEventListener('transitionend', function() { part.style.height = ''; }, { once: true });
		}
		else
		{
			part.offsetWidth; // the animation starts from here
			part.style.height = '';
		}
		part.classList.toggle('in', open);
	}

	function toggleFold(e)
	{
		e.preventDefault();
		var part = targetOf(this);
		var open = !part.classList.contains('in');
		if (open)
		{
			$(this.getAttribute('data-parent')).find('.collapse.in').each(function() { fold(this, false); });
		}
		fold(part, open);
	}


	/*** CLICKS *********************************************************/

	$(function()
	{
		$('html').on('click', closeMenus);
		$('body')
			.on('click', '[data-toggle="dropdown"]', toggleMenu)
			.on('click', '[data-toggle="collapse"]', toggleFold)
			.on('click', '[data-toggle="tab"]', function(e)
			{
				e.preventDefault();
				showTab(this);
			})
			.on('click', '[data-toggle="modal"]', function(e)
			{
				e.preventDefault();
				$(targetOf(this)).modal();
			})
			.on('click', '[data-dismiss="modal"]', function(e)
			{
				e.preventDefault();
				closeWindow($(this).closest('.modal')[0]);
			});
	});
}(jQuery));
